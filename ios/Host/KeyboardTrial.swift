// SPDX-License-Identifier: Apache-2.0
import Foundation

// Fixed fictional prompts, one pending numeric score and aggregates only.
// The view discards the editable field at Finish. No transcript or key history.
struct KeyboardTrial {
    enum Board: String, CaseIterable {
        case apple = "Apple"
        case swipeLab = "SwipeLab"

        var other: Board { self == .apple ? .swipeLab : .apple }
    }

    enum Run: String, CaseIterable {
        case quick = "Quick check"
        case paired = "Paired comparison"

        var prompts: [String] {
            switch self {
            case .quick:
                return [
                    "please bring the blue folder to lunch",
                    "can we meet outside after the movie",
                    "my brother left his phone in the car",
                    "send the new price before our meeting"
                ]
            case .paired:
                // Evaluation only. Alternate work and personal tasks. Each half
                // has 40 words and gives each keyboard two of each kind first.
                return [
                    "Please ask the field crew to verify the shipping address",
                    "The house keys are inside the pocket of my jacket",
                    "We need the signed estimate before they approve the purchase",
                    "Please leave enough room beside the gate for my bike",
                    "Do not send the invoice until they confirm the price",
                    "Did you pack the snacks and towels for the beach",
                    "Can you check whether the revised drawings include that change",
                    "Our train leaves soon so meet me near the stairs"
                ]
            }
        }
    }

    struct Step {
        let board: Board
        let prompt: String
        let endsBlock: Bool

        var target: String { String(prompt.split(separator: " ").last ?? "") }
    }

    struct Score {
        let words: Int
        let edits: Int
        let seconds: Double
    }

    enum Observation: String, CaseIterable {
        case unknown = "Unsure"
        case yes = "Yes"
        case no = "No"
    }

    struct Report {
        var observedCounts = true
        var actions = 0
        var repairedWords = 0
        var spelled = 0
        var firstCorrect: Observation = .unknown
        var earlierChange: Observation = .unknown
        // Missing effort ratings never contribute a zero.
        var fingers = -1
        var grip = -1

        var valid: Bool {
            guard (-1...10).contains(fingers), (-1...10).contains(grip) else { return false }
            return !observedCounts || ((0...999).contains(actions) &&
                (0...99).contains(repairedWords) && (0...99).contains(spelled) &&
                (repairedWords == 0 || actions > 0))
        }
    }

    struct Rating {
        var sum = 0
        var count = 0
        var mean: Double? { count > 0 ? Double(sum) / Double(count) : nil }

        mutating func add(_ value: Int) {
            guard (0...10).contains(value) else { return }
            sum += value
            count += 1
        }
    }

    struct Totals {
        var sentences = 0
        var words = 0
        var edits = 0
        var countedWords = 0
        var actions = 0
        var repairedWords = 0
        var spelled = 0
        var earlierChanges = 0
        var uncertainChanges = 0
        var firstHits = 0
        var observedTargets = 0
        var seconds = 0.0
        var fingers = Rating()
        var grip = Rating()

        var actionsPer100: Double? {
            countedWords > 0 ? 100 * Double(actions) / Double(countedWords) : nil
        }

        var errorsPer100: Double? {
            words > 0 ? 100 * Double(edits) / Double(words) : nil
        }
    }

    private(set) var run: Run = .quick
    private(set) var steps: [Step] = []
    private(set) var index = 0
    private(set) var started: Double?
    private(set) var pending: Score?
    private(set) var totals: [Board: Totals] = [:]
    private(set) var retries = 0

    var current: Step? { steps.indices.contains(index) ? steps[index] : nil }

    mutating func begin(_ run: Run, first: Board) {
        guard steps.isEmpty else { return }
        self.run = run
        let prompts = run.prompts
        let half = prompts.count / 2
        // ABBA. Repeat each message exactly once, always with the other
        // keyboard and always after a complete pass through the prompt set.
        for (board, offset) in [(first, 0), (first.other, half), (first.other, 0), (first, half)] {
            for i in 0..<half {
                steps.append(Step(board: board, prompt: prompts[offset + i], endsBlock: i + 1 == half))
            }
        }
    }

    mutating func start(at time: Double) {
        guard current != nil, pending == nil, started == nil, time.isFinite, time >= 0 else { return }
        started = time
    }

    mutating func finish(_ text: String, at time: Double) {
        guard let start = started, let step = current, time.isFinite, time > start,
              text.utf8.count <= 512 else { return }
        let actual = Self.tokens(text)
        guard !actual.isEmpty else { return }
        let expected = Self.tokens(step.prompt)
        pending = Score(words: expected.count, edits: Self.distance(expected, actual),
                        seconds: time - start)
        started = nil
    }

    mutating func retry() {
        if started != nil || pending != nil { retries += 1 }
        pending = nil
        started = nil
    }

    mutating func record(_ report: Report) {
        guard let step = current, let score = pending, report.valid else { return }
        var sum = totals[step.board, default: Totals()]
        sum.sentences += 1
        sum.words += score.words
        sum.edits += score.edits
        sum.seconds += score.seconds
        if report.observedCounts {
            sum.countedWords += score.words
            sum.actions += report.actions
            sum.repairedWords += report.repairedWords
            sum.spelled += report.spelled
        }
        if report.firstCorrect != .unknown {
            sum.observedTargets += 1
            if report.firstCorrect == .yes { sum.firstHits += 1 }
        }
        if report.earlierChange == .yes { sum.earlierChanges += 1 }
        if report.earlierChange == .unknown { sum.uncertainChanges += 1 }
        if step.endsBlock {
            sum.fingers.add(report.fingers)
            sum.grip.add(report.grip)
        }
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
