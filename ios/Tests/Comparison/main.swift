// SPDX-License-Identifier: Apache-2.0
import Foundation

// Compile alongside ios/Host/KeyboardTrial.swift without UIKit.
for _ in 0..<32 {
    var session = KeyboardTrial()
    session.start(at: 1)
    precondition(session.started == nil)
    session.begin()
    session.begin()
    let schedule = session.steps
    precondition(schedule.count == 8)
    for i in 0..<4 {
        precondition(schedule[i].board != schedule[i + 4].board)
        precondition(schedule[i].prompt == schedule[i + 4].prompt)
    }
    for board in KeyboardTrial.Board.allCases {
        let prompts = schedule.filter { $0.board == board }.map { $0.prompt }
        precondition(prompts.sorted() == KeyboardTrial.prompts.sorted())
        precondition(schedule.prefix(4).filter { $0.board == board }.count == 2)
    }

    session.record(repairs: 1, spelled: 1, changed: true)
    precondition(session.totals.isEmpty)
    let first = schedule[0].prompt
    session.start(at: 10)
    session.start(at: 11)
    session.finish(first, at: 9)
    session.finish("   ", at: 12)
    session.finish(String(repeating: "x", count: 513), at: 12)
    precondition(session.pending == nil && session.started == 10)
    session.finish("extra " + first, at: 13)
    precondition(session.pending?.edits == 1 && session.pending?.seconds == 3)
    session.retry()
    precondition(session.started == nil && session.index == 0 && session.totals.isEmpty)

    for step in schedule {
        session.start(at: 1)
        let text = step.prompt.uppercased().replacingOccurrences(of: " ", with: "\n  ")
        session.finish(" " + text + " ", at: 5)
        session.finish("ignore this", at: 6)
        precondition(session.pending?.edits == 0 && session.pending?.seconds == 4)
        session.record(repairs: 1, spelled: 2, changed: step.board == .swipeLab)
        session.record(repairs: 50, spelled: 50, changed: true)
    }
    precondition(session.current == nil && session.pending == nil)
    for board in KeyboardTrial.Board.allCases {
        guard let score = session.totals[board] else { fatalError("Missing totals") }
        precondition(score.sentences == 4 && score.seconds == 16)
        precondition(score.words == 29 && score.edits == 0)
        precondition(score.repairs == 4 && score.spelled == 8)
        precondition(score.earlierChanges == (board == .swipeLab ? 4 : 0))
    }
}
print("Device trial scheduling, scoring and retry checks passed.")
