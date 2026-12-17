// SPDX-License-Identifier: Apache-2.0
import Foundation

// This value holds synthetic prompts, one pending score and aggregate numbers.
// The view owns the editable field. No transcription is kept here.
struct KeyboardTrial {
    enum Board: String, CaseIterable {
        case apple = "Apple"
        case swipeLab = "SwipeLab"
    }

    struct Step {
        let board: Board
        let prompt: String
    }

    struct Score {
        let words: Int
        let edits: Int
        let seconds: Double
    }

    struct Totals {
        var sentences = 0
        var words = 0
        var edits = 0
        var repairs = 0
        var spelled = 0
        var earlierChanges = 0
        var seconds = 0.0
    }

    static let prompts = [
        "please bring the blue folder to lunch",
        "can we meet outside after the movie",
        "my brother left his phone in the car",
        "send the new price before our meeting"
    ]

    private(set) var steps: [Step] = []
    private(set) var index = 0
    private(set) var started: Double?
    private(set) var pending: Score?
    private(set) var totals: [Board: Totals] = [:]

    var current: Step? { steps.indices.contains(index) ? steps[index] : nil }

    mutating func begin() {
        guard steps.isEmpty else { return }
        let prompts = Self.prompts.shuffled()
        let a: Board = Bool.random() ? .apple : .swipeLab
        let b: Board = a == .apple ? .swipeLab : .apple
        // Each keyboard gets half the prompts first and half as repeats.
        for (board, group) in [(a, 0), (b, 2), (b, 0), (a, 2)] {
            for i in group..<(group + 2) {
                steps.append(Step(board: board, prompt: prompts[i]))
            }
        }
    }

    mutating func start(at time: Double) {
        guard current != nil, pending == nil, started == nil else { return }
        started = time
    }

    mutating func finish(_ text: String, at time: Double) {
        guard let start = started, let step = current, time > start,
              text.utf8.count <= 512 else { return }
        let actual = Self.tokens(text)
        guard !actual.isEmpty else { return }
        let expected = Self.tokens(step.prompt)
        pending = Score(words: expected.count, edits: Self.distance(expected, actual),
                        seconds: time - start)
        started = nil
    }

    mutating func retry() {
        pending = nil
        started = nil
    }

    mutating func record(repairs: Int, spelled: Int, changed: Bool) {
        guard let step = current, let score = pending, repairs >= 0, spelled >= 0 else { return }
        var sum = totals[step.board, default: Totals()]
        sum.sentences += 1
        sum.words += score.words
        sum.edits += score.edits
        sum.seconds += score.seconds
        sum.repairs += repairs
        sum.spelled += spelled
        sum.earlierChanges += changed ? 1 : 0
        totals[step.board] = sum
        pending = nil
        index += 1
    }

    private static func tokens(_ text: String) -> [Substring] {
        text.lowercased().split(whereSeparator: { $0.isWhitespace })
    }

    // Minimum word insertions, omissions and substitutions. An extra word
    // counts once and does not cause every word after it to be marked wrong.
    private static func distance(_ reference: [Substring], _ actual: [Substring]) -> Int {
        var row = Array(0...actual.count)
        for (i, word) in reference.enumerated() {
            var next = [i + 1]
            for (j, typed) in actual.enumerated() {
                let replace = row[j] + (word == typed ? 0 : 1)
                next.append(min(replace, row[j + 1] + 1, next[j] + 1))
            }
            row = next
        }
        return row[actual.count]
    }
}
