// SPDX-License-Identifier: Apache-2.0
import Foundation

/// No document or recorded swipes. Only the displayed example can be revised.
struct PredictionTrial {
    struct TaskWord: Equatable {
        let prefix: String
        let target: String
        let familiar: Bool
        init(_ prefix: String, _ word: String, familiar: Bool = false) {
            self.prefix = prefix.isEmpty ? "" : prefix + " "
            target = word
            self.familiar = familiar
        }
    }

    // Diagnostic examples only. Exclude these from training and claims of unseen performance.
    static let examples: [TaskWord] = [
        .init("Could you call my", "mother", familiar: true),
        .init("Please use my", "other", familiar: true),
        .init("We should save the", "money", familiar: true),
        .init("", "does", familiar: true),
        .init("I chose", "this", familiar: true),
        .init("Pick up apples", "and", familiar: true),
        .init("The trainer mentioned my", "abs", familiar: true),
        .init("", "yep", familiar: true),
        .init("Say hello to", "Terri", familiar: true),
        .init("Send me the entry", "code", familiar: true),
        .init("That box is much", "too", familiar: true),
        .init("Open the attachment I", "sent", familiar: true),
        .init("Is that the right", "platform"),
        .init("The tenant wants a new", "lease"),
        .init("Please check the delivery", "window"),
        .init("I put both keys in the", "drawer"),
        .init("We can meet by the", "elevator"),
        .init("Can you check the cable", "length"),
        .init("I left my lunch on the", "counter"),
        .init("The plumber fixed the", "leak"),
        .init("Please include the total for", "labor"),
        .init("The vendor forgot the", "warranty"),
        .init("The park is still closed for", "repairs"),
        .init("There is space in the", "garage")
    ]

    struct Counts {
        private(set) var attempts = 0, baseFirst = 0, contextFirst = 0, baseThree = 0, contextThree = 0
        private(set) var fixes = 0, harms = 0, absent = 0, empty = 0
        private(set) var keyboardFirst = 0, keyboardThree = 0
        private var msBins = Array(repeating: 0, count: 251)

        mutating func add(control: Int, context: Int, count: Int, live: Int, ms: Double) {
            attempts += 1
            if control == 1 { baseFirst += 1 }
            if context == 1 { contextFirst += 1 }
            if (1...3).contains(control) { baseThree += 1 }
            if (1...3).contains(context) { contextThree += 1 }
            if control != 1 && context == 1 { fixes += 1 }
            if control == 1 && context != 1 { harms += 1 }
            if live == 1 { keyboardFirst += 1 }
            if (1...3).contains(live) { keyboardThree += 1 }
            if control == 0 { absent += 1 }
            if count == 0 { empty += 1 }
            msBins[Int(min(ms.rounded(.up), 250))] += 1
        }

        var p95: String {
            guard attempts > 0 else { return "—" }
            var sum = 0
            for (ms, count) in msBins.enumerated() {
                sum += count
                if sum * 100 >= attempts * 95 {
                    return ms == 250 ? ">249 ms" : "≤\(ms) ms"
                }
            }
            return "—"
        }
    }

    struct Preview {
        let token: UUID
        let options: [String]
        var word: String?
        var edited = false
    }

    private(set) var order = [TaskWord]()
    private(set) var preview: Preview?
    private(set) var total = Counts(), familiar = Counts(), other = Counts()
    private(set) var corrections = 0, undos = 0, invalid = 0
    private(set) var token = UUID()
    var current: TaskWord? { order.indices.contains(index) ? order[index] : nil }
    private(set) var index = 0

    mutating func begin() {
        guard order.isEmpty else { return }
        order = Self.examples.shuffled()
    }

    /// Score once on lift, before showing anything the writer can change.
    mutating func record(_ id: UUID, count: Int, control: Int, context: Int,
                         choices: [String], milliseconds: Double) {
        guard id == token, preview == nil, let item = current else { return }
        guard (0...32).contains(count), (0...count).contains(control),
              (0...count).contains(context), (context == 0) == (control == 0),
              choices.count <= 3, milliseconds.isFinite, milliseconds >= 0 else {
            invalid += 1
            return
        }
        let rank = choices.firstIndex { $0.lowercased() == item.target.lowercased() }.map { $0 + 1 } ?? 0
        total.add(control: control, context: context, count: count, live: rank, ms: milliseconds)
        if item.familiar {
            familiar.add(control: control, context: context, count: count, live: rank, ms: milliseconds)
        } else {
            other.add(control: control, context: context, count: count, live: rank, ms: milliseconds)
        }
        preview = Preview(token: id, options: choices, word: choices.first)
    }

    /// One explicit tap can revise only the app-owned slot for this gesture.
    mutating func choose(_ word: String?, id: UUID) {
        guard id == token, var p = preview, p.token == id, !p.edited,
              p.word != nil, p.word != word else { return }
        if let word = word {
            guard p.options.contains(word) else { return }
            corrections += 1
        } else {
            undos += 1
        }
        p.word = word
        p.edited = true
        preview = p
    }

    mutating func advance(_ id: UUID) {
        guard token == id, preview != nil else { return }
        preview = nil
        index += 1
        token = UUID()
    }

    mutating func reject(_ id: UUID) {
        guard id == token, preview == nil, current != nil else { return }
        invalid += 1
        token = UUID()
    }

    mutating func end() {
        preview = nil
        index = order.count
        token = UUID()
    }

    mutating func interrupt() {
        if preview != nil { advance(token) }
        else { token = UUID() }
    }
}
