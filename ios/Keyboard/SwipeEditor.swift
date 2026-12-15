// SPDX-License-Identifier: Apache-2.0
import Foundation

/// Single-threaded boundary between candidate generation and the host editor.
/// A ranker receives a prefix and returns words. Only this adapter can issue
/// the one insertion for a pending gesture, regardless of who ranked it.
final class SwipeEditor {
    struct Anchor: Equatable {
        let document: UUID
        let before: String?
        let after: String?
        private let beforeByteCount: Int?
        private let afterByteCount: Int?

        init?(document: UUID, hasText: Bool, selection: String?,
              before: String?, after: String?) {
            guard selection?.isEmpty != false else { return nil }
            // An empty editor may expose nil on both sides. Do not interpret
            // an existing document with no visible context as empty.
            let visibleText = before?.isEmpty == false || after?.isEmpty == false
            guard visibleText == hasText else { return nil }
            self.document = document
            // A cursor move in repeated text can leave both windows unchanged.
            // Keep the lengths the proxy exposed, without retaining more text.
            beforeByteCount = before?.utf8.count
            afterByteCount = after?.utf8.count
            self.before = before.map { String($0.suffix(128)) }
            self.after = after.map { String($0.prefix(16)) }
        }

        static func == (lhs: Anchor, rhs: Anchor) -> Bool {
            // Swift String equality accepts canonically equivalent spellings.
            // Revalidate the actual bytes of the retained editor context.
            lhs.document == rhs.document &&
                lhs.beforeByteCount == rhs.beforeByteCount &&
                lhs.afterByteCount == rhs.afterByteCount &&
                (lhs.before ?? "").utf8.elementsEqual((rhs.before ?? "").utf8) &&
                (lhs.after ?? "").utf8.elementsEqual((rhs.after ?? "").utf8)
        }
    }

    enum Result: Equatable {
        case ignored, invalidated, noMatch, inserted
        case choices([String])
    }

    private enum Stage {
        case tracking, ranking, choosing([String])
    }

    private struct Pending {
        let token = UUID()
        let anchor: Anchor
        let instant: Bool
        let shifted: Bool
        var stage = Stage.tracking
    }

    private var pending: Pending?
    var isPending: Bool { pending != nil }

    func cancel() { pending = nil }

    func begin(at anchor: Anchor?, instant: Bool, shifted: Bool) {
        pending = anchor.map { Pending(anchor: $0, instant: instant, shifted: shifted) }
    }

    func lift(at anchor: Anchor?) -> (token: UUID, preceding: String)? {
        guard let request = pending, case .tracking = request.stage else { return nil }
        guard request.anchor == anchor else { cancel(); return nil }
        pending?.stage = .ranking
        return (request.token, request.anchor.before ?? "")
    }

    func complete(_ token: UUID, words: [String], at anchor: Anchor?,
                  insert: (String) -> Void) -> Result {
        guard let request = pending, request.token == token,
              case .ranking = request.stage else { return .ignored }
        guard request.anchor == anchor else { cancel(); return .invalidated }
        guard let first = words.first, !first.isEmpty else { cancel(); return .noMatch }
        if request.instant { return commit(first, for: request, insert: insert) }
        pending?.stage = .choosing(words)
        return .choices(words)
    }

    func isChoosing(at anchor: Anchor?) -> Bool {
        guard let request = pending, case .choosing = request.stage else { return false }
        return request.anchor == anchor
    }

    func choose(_ token: UUID, word: String, at anchor: Anchor?,
                insert: (String) -> Void) -> Result {
        guard let request = pending, request.token == token,
              case .choosing(let choices) = request.stage else { return .ignored }
        guard request.anchor == anchor else { cancel(); return .invalidated }
        guard !word.isEmpty, choices.contains(word) else { return .ignored }
        return commit(word, for: request, insert: insert)
    }

    private func commit(_ word: String, for request: Pending, insert: (String) -> Void) -> Result {
        var prefix = ""
        if let last = request.anchor.before?.last, !last.isWhitespace, !"([{“‘'/–-".contains(last) {
            prefix = " "
        }
        let shown = request.shifted ? word.prefix(1).uppercased() + String(word.dropFirst()) : word
        // The host can call back synchronously while handling an insertion.
        cancel()
        insert(prefix + shown)
        return .inserted
    }
}
