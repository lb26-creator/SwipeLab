// SPDX-License-Identifier: Apache-2.0
import Foundation

/// Memory only, UI thread; a nil field means eligibility is unknown or denied.
/// No host context is used for additions: the user spells in a local draft.
final class PersonalVocabulary {
    private var field: UUID?
    private(set) var entries: [String] = []
    private(set) var draft = ""
    private(set) var editing = false
    private let invalidate: () -> Void

    init(invalidate: @escaping () -> Void) { self.invalidate = invalidate }
    var enabled: Bool { field != nil }
    static func allows(secure: Bool?, standardKeyboard: Bool, correctionAllowed: Bool,
                       spellingAllowed: Bool, markedContentType: Bool) -> Bool {
        secure == false && standardKeyboard && correctionAllowed && spellingAllowed && !markedContentType
    }

    var editLabel: String {
        editing ? "Finish editing personal words" :
            (enabled ? "Edit personal words" : "Enable personal words for this field")
    }
    var editValue: String { enabled ? "\(entries.count) of 32 words" : "Off" }
    var payload: String { entries.joined(separator: "\n") }

    @discardableResult
    func sync(_ current: UUID?) -> Bool {
        if enabled && field != current { reset(); return false }
        return current != nil
    }

    func open(_ current: UUID?) -> Bool {
        guard sync(current), let current = current else { return false }
        field = current
        editing = true
        draft = ""
        invalidate()
        return true
    }

    func close() {
        editing = false
        draft = ""
        invalidate()
    }

    func reset() {
        field = nil
        entries.removeAll()
        close()
    }

    func type(_ letter: String) {
        guard editing, draft.utf8.count < 25, letter.utf8.count == 1,
              let byte = letter.utf8.first, Self.isLetter(byte) else { return }
        draft += letter
    }

    func backspace() { if editing && !draft.isEmpty { draft.removeLast() } }

    func add() -> Bool {
        guard editing, entries.count < 32, (2...24).contains(draft.utf8.count),
              Set(draft.lowercased()).count > 1,
              !entries.contains(where: { $0.lowercased() == draft.lowercased() }) else { return false }
        entries.append(draft)
        draft = ""
        invalidate()
        return true
    }

    func remove() -> Bool {
        guard editing, let index = entries.firstIndex(where: { $0.lowercased() == draft.lowercased() }) else { return false }
        entries.remove(at: index)
        draft = ""
        invalidate()
        return true
    }

    func contains(_ word: String) -> Bool {
        entries.contains { $0.lowercased() == word.lowercased() }
    }

    func removeCandidate(_ word: String) -> Bool {
        guard enabled, let index = entries.firstIndex(where: { $0.lowercased() == word.lowercased() }) else { return false }
        entries.remove(at: index)
        invalidate()
        return true
    }

    private static func isLetter(_ byte: UInt8) -> Bool {
        (65...90).contains(byte) || (97...122).contains(byte)
    }
}
