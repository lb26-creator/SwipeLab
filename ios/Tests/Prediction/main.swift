// SPDX-License-Identifier: Apache-2.0
import Foundation

var trial = PredictionTrial()
trial.begin()
let start = trial.token
let initial = trial.order
trial.begin()
precondition(trial.order == initial && initial.count == 24 && initial.filter { $0.familiar }.count == 12)
precondition(Set(initial.map { $0.prefix + $0.target }).count == initial.count)
precondition(initial.allSatisfy { $0.prefix.utf8.count <= 256 && (2...24).contains($0.target.count) })
func score(_ token: UUID, _ control: Int, _ context: Int, _ count: Int = 32, _ timing: Double = 0.6) {
    let options = count == 0 ? [] : ["wronganswer", trial.current?.target ?? "none", "another"]
    trial.record(token, count: count, control: control, context: context, choices: options, milliseconds: timing)
}
score(start, 0, 1)
score(start, 33, 1)
score(start, 1, 1, 32, .nan)
precondition(trial.invalid == 3 && trial.total.attempts == 0)
score(start, 4, 1)
score(start, 1, 4)
let target = trial.current!.target
trial.choose("invalid", id: start)
precondition(trial.preview?.word == "wronganswer")
trial.choose(target, id: start)
trial.choose(nil, id: start)
precondition(trial.preview?.word == target && trial.corrections == 1 && trial.undos == 0)
precondition(trial.total.fixes == 1 && trial.total.keyboardFirst == 0 && trial.total.keyboardThree == 1)
trial.advance(start)
trial.advance(start)
score(start, 1, 2)
precondition(trial.index == 1 && trial.preview == nil)
score(trial.token, 1, 4, 32, 254.2)
trial.choose(nil, id: start)
precondition(trial.preview?.word != nil)
trial.choose(nil, id: trial.token)
precondition(trial.undos == 1 && trial.preview?.word == nil)
trial.interrupt()
let stale = trial.token
trial.interrupt()
score(stale, 1, 1)
score(trial.token, 0, 0, 0)
trial.advance(trial.token)
score(trial.token, 0, 0)
trial.advance(trial.token)
precondition(trial.total.absent == 2 && trial.total.empty == 1 && trial.total.harms == 1)
precondition(trial.total.baseFirst == 1 && trial.total.contextFirst == 1 && trial.total.p95 == ">249 ms")
while trial.current != nil {
    score(trial.token, 1, 1)
    trial.advance(trial.token)
}
precondition(trial.total.attempts == 24 && trial.total.p95 == "≤1 ms")
precondition(trial.familiar.attempts == 12 && trial.other.attempts == 12)
precondition(trial.total.baseThree == 21 && trial.total.contextThree == 21)
trial = PredictionTrial()
precondition(trial.total.attempts == 0 && trial.current == nil && trial.preview == nil)
trial.begin()
let last = trial.token
trial.reject(last)
score(last, 1, 1)
precondition(trial.invalid == 1 && trial.total.attempts == 0)
score(trial.token, 8, 1)
trial.end()
precondition(trial.current == nil && trial.preview == nil && trial.total.attempts == 1)
print("Prediction scores, missing words, repair, undo, cancellation and reset passed.")
