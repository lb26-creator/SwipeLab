// SPDX-License-Identifier: Apache-2.0
import SwiftUI

struct KeyboardTrialView: View {
    @Environment(\.scenePhase) private var scenePhase
    @FocusState private var focused: Bool
    @State private var trial = KeyboardTrial()
    @State private var entry = ""
    @State private var repairs = 0
    @State private var spelled = 0
    @State private var changed = false
    @State private var confirmReset = false

    var body: some View {
        Form {
            if trial.steps.isEmpty {
                introduction
            } else if let step = trial.current {
                if let score = trial.pending {
                    review(step, score: score)
                } else {
                    input(step)
                }
            } else {
                results
            }
        }
        .navigationTitle("Compare keyboards")
        .navigationBarTitleDisplayMode(.inline)
        .toolbar {
            ToolbarItem(placement: .navigationBarTrailing) {
                if !trial.steps.isEmpty {
                    Button("Reset") { confirmReset = true }
                }
            }
        }
        .confirmationDialog("Clear this trial and all scores?", isPresented: $confirmReset,
                            titleVisibility: .visible) {
            Button("Clear trial", role: .destructive) {
                clearAttempt()
                trial = KeyboardTrial()
            }
        }
        .onChange(of: scenePhase) { phase in
            if phase == .background && trial.pending == nil { clearAttempt() }
        }
        .onDisappear { clearAttempt() }
    }

    private var introduction: some View {
        Section {
            Text("Type four short messages twice, once with each keyboard. The app chooses the order.")
            Text("Use English Apple QuickPath and SwipeLab Instant. Keep your usual Apple settings. Use the globe to switch. The app cannot verify which keyboard you chose.")
            Text("Use only the sample messages. The app clears your entry after scoring. Totals stay in memory until you reset or leave.")
            Button("Begin comparison") { trial.begin() }
        }
    }

    @ViewBuilder
    private func input(_ step: KeyboardTrial.Step) -> some View {
        Section("\(trial.index + 1) of \(trial.steps.count) · \(step.board.rawValue)") {
            Text(step.prompt).font(.headline)
            TextEditor(text: $entry)
                .focused($focused)
                .frame(minHeight: 72)
                .accessibilityLabel("Type the sample message")
            if trial.started == nil {
                if entry.isEmpty {
                    Button("Start timer") { trial.start(at: ProcessInfo.processInfo.systemUptime) }
                        .disabled(!focused)
                } else {
                    Button("Clear and prepare") { entry = "" }
                }
            } else {
                Button("Finish message") {
                    trial.finish(entry, at: ProcessInfo.processInfo.systemUptime)
                    if trial.pending != nil {
                        focused = false
                        entry = ""
                    }
                }
                .disabled(entry.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty ||
                          entry.utf8.count > 512)
            }
        }
        Section {
            if trial.started == nil {
                Text("Tap the empty field. Use the globe to select \(step.board.rawValue), then start the timer before typing.")
            } else {
                Text("Timer running. Repair errors as you normally would. Count each word you fix or have to spell by hand.")
                if entry.utf8.count > 512 {
                    Text("Entry too long. Start over with just the sample message.")
                }
                Button("Restart this attempt") { clearAttempt() }
            }
        }
    }

    @ViewBuilder
    private func review(_ step: KeyboardTrial.Step, score: KeyboardTrial.Score) -> some View {
        Section(step.board.rawValue) {
            Text(step.prompt).font(.headline)
            LabeledContent("Final word errors", value: String(score.edits))
            LabeledContent("Time", value: seconds(score.seconds))
        }
        Section("What happened while typing?") {
            Stepper("Word repairs · \(repairs)", value: $repairs, in: 0...99)
            Stepper("Words typed by tap · \(spelled)", value: $spelled, in: 0...99)
            Toggle("An earlier word changed on its own", isOn: $changed)
            Text("Count one repair per word you had to fix. Include words you repaired by tapping in both counts.")
                .font(.footnote)
        }
        Section {
            Button(trial.index + 1 == trial.steps.count ? "Show results" : "Save and continue") {
                trial.record(repairs: repairs, spelled: spelled, changed: changed)
                clearAttempt()
            }
            Button("Wrong keyboard or interruption? Retry") { clearAttempt() }
        }
    }

    @ViewBuilder
    private var results: some View {
        ForEach(KeyboardTrial.Board.allCases, id: \.self) { board in
            if let totals = trial.totals[board] {
                Section(board.rawValue) {
                    LabeledContent("Total time", value: seconds(totals.seconds))
                    LabeledContent("Final word errors", value: "\(totals.edits) in \(totals.words) words")
                    LabeledContent("Repairs per 100 words",
                                   value: String(format: "%.1f", 100 * Double(totals.repairs) / Double(totals.words)))
                    LabeledContent("Word repairs", value: String(totals.repairs))
                    LabeledContent("Words typed by tap", value: String(totals.spelled))
                    LabeledContent("Messages with earlier changes", value: String(totals.earlierChanges))
                }
            }
        }
        Section {
            Text("Time includes repairs. Final errors count missing, extra and substituted words. Case and extra whitespace are ignored. Repairs, taps and earlier changes are self-reported.")
            Text("These results cover one short session. Record the totals before leaving.")
        }
    }

    private func seconds(_ value: Double) -> String {
        String(format: "%.1f s", value)
    }

    private func clearAttempt() {
        focused = false
        entry = ""
        repairs = 0
        spelled = 0
        changed = false
        trial.retry()
    }
}
