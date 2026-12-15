// SPDX-License-Identifier: Apache-2.0
import Foundation

// Run the production editor without UIKit, a real keyboard or user data.
final class RecordingHost {
    var document = UUID()
    var before: String? = "Send"
    var after: String? = " today"
    var selection: String?
    var hasText = true
    var onInsert: (() -> Void)?
    private(set) var operations: [String] = []
    var text: String { (before ?? "") + (selection ?? "") + (after ?? "") }

    var anchor: SwipeEditor.Anchor? {
        SwipeEditor.Anchor(document: document, hasText: hasText, selection: selection,
                           before: before, after: after)
    }

    func insert(_ value: String) {
        operations.append(value)
        onInsert?()
        before = (before ?? "") + value
        hasText = true
        selection = nil
    }
}

// Retain completions so the test can deliver them in any order, even twice.
final class DelayedRanker {
    let host = RecordingHost()
    let editor = SwipeEditor()
    typealias Completion = ([String]) -> SwipeEditor.Result
    private var jobs: [UUID: Completion] = [:]

    func start(instant: Bool = true, shifted: Bool = false) -> UUID {
        editor.begin(at: host.anchor, instant: instant, shifted: shifted)
        guard let request = editor.lift(at: host.anchor) else { fatalError("Expected a valid lift") }
        let token = request.token
        jobs[token] = { [host, editor] words in
            editor.complete(token, words: words, at: host.anchor, insert: host.insert)
        }
        return token
    }

    func deliver(_ token: UUID, _ words: [String] = ["money", "mother"]) -> SwipeEditor.Result {
        guard let complete = jobs[token] else { fatalError("Unknown test job") }
        return complete(words)
    }

    func choose(_ token: UUID, _ word: String) -> SwipeEditor.Result {
        editor.choose(token, word: word, at: host.anchor, insert: host.insert)
    }
}

func test(_ name: String, _ run: (DelayedRanker) -> Void) {
    run(DelayedRanker())
    print("PASS \(name)")
}

test("E01 Instant once") { r in
    let token = r.start()
    precondition(r.host.operations.isEmpty)
    precondition(r.deliver(token) == .inserted)
    precondition(r.host.operations == [" money"] && r.host.text == "Send money today")
    precondition(!r.editor.isPending)
}

test("E02 Pick explicit only") { r in
    let token = r.start(instant: false)
    precondition(r.deliver(token) == .choices(["money", "mother"]))
    precondition(r.choose(token, "other") == .ignored)
    precondition(r.host.operations.isEmpty && r.host.text == "Send today")
    precondition(r.choose(token, "mother") == .inserted)
    precondition(r.choose(token, "mother") == .ignored)
    precondition(r.host.operations == [" mother"] && r.host.text == "Send mother today")
}

test("E03 stale cursor") { r in
    let first = r.start()
    r.host.before = "Send "
    r.host.after = "today"
    precondition(r.deliver(first) == .invalidated)
    let next = r.start(instant: false)
    precondition(r.deliver(next) == .choices(["money", "mother"]))
    r.host.before = "Send"
    r.host.after = " today"
    precondition(r.choose(next, "money") == .invalidated)
    precondition(r.host.operations.isEmpty && r.host.text == "Send today")
}

test("E04 changed field with identical text") { r in
    let first = r.start(instant: false)
    r.host.document = UUID()
    precondition(r.deliver(first) == .invalidated)
    let next = r.start(instant: false)
    precondition(r.deliver(next) == .choices(["money", "mother"]))
    r.host.document = UUID()
    precondition(r.choose(next, "money") == .invalidated)
    precondition(r.host.operations.isEmpty && r.host.text == "Send today")
}

test("E05 cancellation") { r in
    let token = r.start()
    r.editor.cancel()
    precondition(r.deliver(token) == .ignored)
    let choice = r.start(instant: false)
    precondition(r.deliver(choice) == .choices(["money", "mother"]))
    r.editor.cancel()
    precondition(r.choose(choice, "mother") == .ignored)
    precondition(r.host.operations.isEmpty && r.host.text == "Send today")
}

test("E06 delayed and reentrant duplicates") { r in
    let token = r.start()
    r.host.onInsert = {
        r.host.onInsert = nil
        precondition(r.deliver(token) == .ignored)
    }
    precondition(r.deliver(token) == .inserted)
    precondition(r.deliver(token) == .ignored)
    precondition(r.host.operations == [" money"] && r.host.text == "Send money today")
}

test("E07 out-of-order results and old buttons") { r in
    let oldButton = r.start(instant: false)
    precondition(r.deliver(oldButton) == .choices(["money", "mother"]))
    let stale = r.start(instant: false)
    let current = r.start(instant: false)
    precondition(r.deliver(current) == .choices(["money", "mother"]))
    precondition(r.deliver(stale, ["wrong"]) == .ignored)
    precondition(r.deliver(current, ["wrong"]) == .ignored)
    precondition(r.choose(oldButton, "money") == .ignored)
    precondition(r.host.operations.isEmpty && r.editor.isChoosing(at: r.host.anchor))
    precondition(r.choose(current, "mother") == .inserted)
    precondition(r.host.operations == [" mother"] && r.host.text == "Send mother today")
}

test("iOS selection and unavailable context") { r in
    let token = r.start()
    r.host.selection = " this"
    precondition(r.host.anchor == nil && r.deliver(token) == .invalidated)
    precondition(r.host.operations.isEmpty && r.host.text == "Send this today")
    r.host.selection = nil
    r.host.before = nil
    r.host.after = nil
    precondition(r.host.anchor == nil)
    r.host.hasText = false
    let empty = r.start()
    r.host.before = ""
    precondition(r.deliver(empty) == .invalidated)
    r.host.before = nil
    let fresh = r.start(shifted: true)
    precondition(r.deliver(fresh) == .inserted)
    precondition(r.host.operations == ["Money"] && r.host.text == "Money")
}

test("iOS lifecycle and bounded context") { r in
    r.editor.begin(at: r.host.anchor, instant: true, shifted: false)
    r.host.after = " tomorrow"
    precondition(r.editor.lift(at: r.host.anchor) == nil && !r.editor.isPending)
    r.host.before = String(repeating: "x", count: 200)
    r.host.after = String(repeating: "y", count: 40)
    precondition(r.host.anchor?.before?.count == 128 && r.host.anchor?.after?.count == 16)
    let token = r.start()
    precondition(r.deliver(token, []) == .noMatch)
    precondition(r.deliver(token) == .ignored && r.host.operations.isEmpty)
}

test("iOS repeated text and delayed cursor notification") { r in
    r.host.before = String(repeating: "a", count: 130)
    r.host.after = String(repeating: "a", count: 18)
    let original = r.host.text
    let first = r.start()
    // Move one position without notifying the editor. The retained windows
    // are identical on both sides, even though the visible lengths changed.
    r.host.before = String(repeating: "a", count: 131)
    r.host.after = String(repeating: "a", count: 17)
    precondition(r.host.text == original && r.deliver(first) == .invalidated)
    let pick = r.start(instant: false)
    precondition(r.deliver(pick) == .choices(["money", "mother"]))
    r.host.after = String(repeating: "a", count: 18)
    precondition(r.choose(pick, "money") == .invalidated)
    precondition(!r.editor.isPending && r.host.operations.isEmpty)
}

test("iOS equivalent Unicode with changed bytes") { r in
    r.host.before = "\u{00E9}e\u{301}"
    let first = r.start()
    // Both strings contain two identical-looking letters and five UTF-8 bytes.
    r.host.before = "e\u{301}\u{00E9}"
    precondition(r.deliver(first) == .invalidated && r.host.operations.isEmpty)
    let fresh = r.start()
    precondition(r.deliver(fresh) == .inserted && r.host.operations == [" money"])
}

test("iOS wrong first choice stays committed after another gesture") { r in
    // Supply a mistaken first choice directly. This tests edit permissions,
    // independent of how the ranker generated the shortlist.
    r.host.before = ""
    r.host.after = ""
    r.host.hasText = false
    let first = r.start(shifted: true)
    precondition(r.deliver(first, ["this", "does"]) == .inserted && r.host.text == "This")
    let second = r.start()
    precondition(r.deliver(first, ["does"]) == .ignored)
    precondition(r.deliver(second, ["works"]) == .inserted)
    precondition(r.host.operations == ["This", " works"] && r.host.text == "This works")
}
