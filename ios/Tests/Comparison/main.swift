// SPDX-License-Identifier: Apache-2.0
import Foundation

// Compile alongside ios/Host/KeyboardTrial.swift without UIKit.
for run in KeyboardTrial.Run.allCases {
    let count = run == .quick ? 4 : 8
    let wordCount = run == .quick ? 29 : 80
    precondition(Set(run.prompts).count == count)
    if run == .paired {
        precondition(run.prompts.allSatisfy { $0.split(separator: " ").count == 10 })
    }
    for first in KeyboardTrial.Board.allCases {
        var session = KeyboardTrial()
        session.start(at: 1)
        precondition(session.started == nil && session.current == nil)
        session.begin(run, first: first)
        session.begin(run, first: first.other)
        let schedule = session.steps
        precondition(schedule.count == count * 2 && schedule.first?.board == first)
        for i in 0..<count {
            precondition(schedule[i].board != schedule[i + count].board)
            precondition(schedule[i].prompt == schedule[i + count].prompt)
            precondition(schedule[i].target == String(schedule[i].prompt.split(separator: " ").last!))
        }
        for board in KeyboardTrial.Board.allCases {
            let tasks = schedule.filter { $0.board == board }
            precondition(tasks.map { $0.prompt }.sorted() == run.prompts.sorted())
            precondition(tasks.filter { $0.endsBlock }.count == 2)
            precondition(schedule.prefix(count).filter { $0.board == board }.count == count / 2)
        }

        session.record(KeyboardTrial.Report())
        precondition(session.totals.isEmpty)
        let prompt = schedule[0].prompt
        session.start(at: .nan)
        session.start(at: -1)
        precondition(session.started == nil)
        session.start(at: 10)
        session.start(at: 11)
        session.finish(prompt, at: 9)
        session.finish(prompt, at: .infinity)
        session.finish("   ", at: 12)
        session.finish(String(repeating: "x", count: 513), at: 12)
        precondition(session.pending == nil && session.started == 10)
        session.finish("extra " + prompt, at: 13)
        precondition(session.pending?.edits == 1 && session.pending?.seconds == 3)
        var invalid = KeyboardTrial.Report()
        invalid.repairedWords = 1
        session.record(invalid)
        precondition(session.pending != nil && session.totals.isEmpty)
        session.retry()
        session.retry()
        precondition(session.started == nil && session.index == 0 && session.totals.isEmpty)
        session.start(at: 2)
        session.retry()
        precondition(session.retries == 2)

        for step in schedule {
            session.start(at: 1)
            let text = step.prompt.uppercased().replacingOccurrences(of: " ", with: "\n  ")
            session.finish(" " + text + " ", at: 5)
            session.finish("ignore this", at: 6)
            precondition(session.pending?.edits == 0 && session.pending?.seconds == 4)
            var observation = KeyboardTrial.Report()
            observation.actions = 3
            observation.repairedWords = 1
            observation.spelled = 2
            observation.firstCorrect = step.board == .swipeLab ? .no : .yes
            observation.earlierChange = step.board == .swipeLab ? .yes : .no
            observation.fingers = 0
            observation.grip = 10
            session.record(observation)
            session.record(observation)
        }
        precondition(session.current == nil && session.pending == nil && session.retries == 2)
        for board in KeyboardTrial.Board.allCases {
            guard let score = session.totals[board] else { fatalError("Missing totals") }
            precondition(score.sentences == count && score.seconds == Double(4 * count))
            precondition(score.words == wordCount && score.edits == 0 && score.errorsPer100 == 0)
            precondition(score.actions == 3 * count && score.repairedWords == count && score.spelled == 2 * count)
            precondition(score.observedTargets == count && score.firstHits == (board == .apple ? count : 0))
            precondition(score.earlierChanges == (board == .swipeLab ? count : 0))
            precondition(score.uncertainChanges == 0 && score.countedWords == wordCount)
            precondition(score.fingers.mean == 0 && score.fingers.count == 2)
            precondition(score.grip.mean == 10 && score.grip.count == 2)
            if run == .paired { precondition(score.actionsPer100 == 30) }
        }
    }
}

// Unknown counts, unobserved targets and unrated burden are not successes or zeroes.
var partial = KeyboardTrial()
partial.begin(.paired, first: .apple)
var unknown = KeyboardTrial.Report()
unknown.observedCounts = false
unknown.actions = 20
partial.start(at: 2)
let missing = partial.steps[0].prompt.split(separator: " ").dropLast().joined(separator: " ")
partial.finish(missing, at: 3)
partial.record(unknown)
let initial = partial.totals[.apple]!
precondition(initial.actionsPer100 == nil && initial.actions == 0 && initial.words == 10)
precondition(initial.edits == 1 && initial.errorsPer100 == 10)
precondition(initial.uncertainChanges == 1 && initial.observedTargets == 0)
precondition(initial.fingers.mean == nil && initial.grip.mean == nil)
partial.start(at: 3)
partial.finish(partial.steps[1].prompt + ".", at: 4)
precondition(partial.pending?.edits == 1)
var known = KeyboardTrial.Report()
known.actions = 2
known.grip = 11
partial.record(known)
precondition(partial.index == 1)
known.grip = 3
partial.record(known)
let mixed = partial.totals[.apple]!
precondition(mixed.countedWords == 10 && mixed.words == 20 && mixed.actionsPer100 == 20)
precondition(mixed.grip.mean == nil)
print("Quick and paired comparison schedules, uncertainty, timing, scores and retries passed.")
