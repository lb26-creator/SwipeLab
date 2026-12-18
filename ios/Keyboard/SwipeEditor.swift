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
        let uppercaseAll: Bool
        var stage = Stage.tracking
    }

    private var pending: Pending?
    var isPending: Bool { pending != nil }

    private(set) var pickOnce = false

    func cancel() {
        pending = nil
        pickOnce = false
    }

    // Ask before committing one uncertain word. There is no post-commit
    // delete/reinsert sequence or retained history of previously entered text.
    func armPickOnce() {
        cancel()
        pickOnce = true
    }

    func begin(at anchor: Anchor?, instant: Bool, shifted: Bool, uppercaseAll: Bool = false) {
        let commitOnLift = instant && !pickOnce
        pickOnce = false
        pending = anchor.map {
            Pending(anchor: $0, instant: commitOnLift, shifted: shifted, uppercaseAll: uppercaseAll)
        }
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
        // Keep the model's order and allow every candidate. A flagged first
        // choice must be selected explicitly, even in Instant mode.
        if request.instant && !ChoicePolicy.requiresPick(first) {
            return commit(first, for: request, insert: insert)
        }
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
        if let last = request.anchor.before?.last, !last.isWhitespace, !"([{“‘'/–-@#$£€¥_".contains(last) {
            prefix = " "
        }
        let shown = Self.display(word, shifted: request.shifted, uppercaseAll: request.uppercaseAll)
        // The host can call back synchronously while handling an insertion.
        cancel()
        insert(prefix + shown)
        return .inserted
    }

    static func display(_ word: String, shifted: Bool, uppercaseAll: Bool) -> String {
        if uppercaseAll { return word.uppercased() }
        return shifted ? word.prefix(1).uppercased() + String(word.dropFirst()) : word
    }
}

/// Shared by the keyboard and the UIKit-free tests. Punctuation changes the
/// next insertion only. The existing text is never edited by these rules.
enum KeyboardPage {
    case letters, numbers, symbols

    var rows: [String]? {
        switch self {
        case .letters: return nil
        case .numbers: return ["1234567890", "-/:;()$&@\"", ".,?!'"]
        case .symbols: return ["[]{}#%^*+=", "_\\|~<>€£¥•", ".,?!'"]
        }
    }

    func afterInserting(_ key: String) -> Self {
        if key == " " || key == "\n" || key == "'" { return .letters }
        return self
    }
}

enum KeyboardCase {
    case literal, sentences, words, uppercase

    func needsShift(before: String?, hasText: Bool, swipe: Bool = false) -> Bool {
        switch self {
        case .literal: return false
        case .uppercase: return true
        case .words, .sentences: break
        }
        guard let before = before, let last = before.last else { return !hasText }
        if self == .words {
            return swipe || last.isWhitespace || "-/([{".contains(last)
        }
        // Swipes supply an intervening space after sentence punctuation.
        // Plain taps still allow decimal points and domain names.
        let suffix = before.suffix(64)
        for c in suffix.reversed() {
            if c.isNewline { return true }
            if c.isWhitespace || "\"')]}”’“‘([".contains(c) { continue }
            return ".!?…".contains(c) && (last.isWhitespace || swipe)
        }
        return before.count < 64
    }
}
