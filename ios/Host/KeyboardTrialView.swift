// SPDX-License-Identifier: Apache-2.0
import SwiftUI

struct KeyboardTrialView: View {
    @Environment(\.scenePhase) private var scenePhase
    @FocusState private var focused: Bool
    @State private var trial = KeyboardTrial()
    @State private var first: KeyboardTrial.Board = Bool.random() ? .apple : .swipeLab
    @State private var entry = ""
    @State private var report = KeyboardTrial.Report()
    @State private var confirmReset = false

    var body: some View {
        Form {
            if trial.steps.isEmpty {
                introduction
            } else if let step = trial.current {
                if trial.pending != nil {
                    review(step)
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
            Button("Clear trial", role: .destructive) { reset() }
        }
        .onChange(of: scenePhase) { phase in
            if phase == .background && trial.pending == nil { clearAttempt() }
        }
        .onDisappear { reset() }
    }

    @ViewBuilder
    private var introduction: some View {
        Section("Use only fictional messages") {
            Text("Keep Full Access off. Use English Apple QuickPath and SwipeLab Instant. Keep your normal Apple settings. Select each keyboard with the globe. The app cannot check your choice.")
            Text("Enter the same messages on both keyboards. Count individual corrections and notice the last word at first lift. Stop if uncomfortable.")
            Text("After Finish the field clears. Only totals remain in memory when you save each score. Leaving this screen or resetting clears the trial.")
        }
        Section("Order") {
            Picker("Start with", selection: $first) {
                ForEach(KeyboardTrial.Board.allCases, id: \.self) { board in
                    Text(board.rawValue).tag(board)
                }
            }
            .pickerStyle(.menu)
            Text("The initial choice is random. When repeating, begin with the other keyboard.")
        }
        Section("Words per keyboard") {
            Button("Quick check · 4 messages · 29 words") { trial.begin(.quick, first: first) }
            Button("Paired comparison · 8 messages · 80 words") { trial.begin(.paired, first: first) }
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
                Text("Tap the empty field. Select \(step.board.rawValue) and start the timer before typing. Watch “\(step.target)” at first lift.")
            } else {
                Text("Timer running. Fix errors as usual, then finish when ready to send.")
                if entry.utf8.count > 512 {
                    Text("Entry too long. Start over with just the sample message.")
                }
                Button("Restart this attempt") { clearAttempt() }
            }
        }
    }

    @ViewBuilder
    private func review(_ step: KeyboardTrial.Step) -> some View {
        Section("\(step.board.rawValue) · \(trial.index + 1) of \(trial.steps.count)") {
            observation("Did “\(step.target)” appear correctly on your first swipe of that word?",
                        answer: $report.firstCorrect)
            Text("Choose Unsure if you tapped it, skipped it or missed the first result.").font(.footnote)
            observation("Did an earlier word change on its own?", answer: $report.earlierChange)
            if report.earlierChange == .yes {
                Text("Check this fictional example in Notes separately. The app cannot identify who changed the text.")
            }
        }
        Section("Corrections") {
            Toggle("I could count my corrections and taps", isOn: $report.observedCounts)
            if report.observedCounts {
                Stepper("Correction actions · \(report.actions)", value: $report.actions, in: 0...999)
                Stepper("Words repaired · \(report.repairedWords)", value: $report.repairedWords, in: 0...99)
                Stepper("Words typed by tap · \(report.spelled)", value: $report.spelled, in: 0...99)
                Text("Count each corrective tap, deletion, cursor move or replacement swipe. Count each word fixed once. A repaired word spelled by hand counts in both word totals.")
                    .font(.footnote)
                if !report.valid {
                    Text("Add the actions used to repair the word or mark the counts unavailable.")
                }
            }
        }
        if step.endsBlock {
            Section("About this block") {
                Text("Rate effort from 0 (none) to 10 (extreme). Rest before continuing.")
                effort("Fingers", value: $report.fingers)
                effort("Grip", value: $report.grip)
            }
        }
        Section {
            Button(trial.index + 1 == trial.steps.count ? "Show results" : "Save and continue") {
                trial.record(report)
                clearAttempt()
            }
            .disabled(!report.valid)
            Button("Wrong keyboard or interruption? Retry") { clearAttempt() }
        }
    }

    private func observation(_ label: String, answer: Binding<KeyboardTrial.Observation>) -> some View {
        VStack(alignment: .leading) {
            Text(label)
            Picker(label, selection: answer) {
                ForEach(KeyboardTrial.Observation.allCases, id: \.self) { value in
                    Text(value.rawValue).tag(value)
                }
            }
            .pickerStyle(.segmented)
            .accessibilityLabel(Text(label))
        }
    }

    private func effort(_ label: String, value: Binding<Int>) -> some View {
        Picker(label, selection: value) {
            Text("Unrated").tag(-1)
            ForEach(0...10, id: \.self) { n in Text(String(n)).tag(n) }
        }
        .pickerStyle(.menu)
    }

    private func number(_ value: Double?) -> String {
        guard let value else { return "Unmeasured" }
        return String(format: "%.1f", value)
    }

    private func rating(_ value: KeyboardTrial.Rating) -> String {
        "\(number(value.mean)) · \(value.count)/2 blocks"
    }

    @ViewBuilder
    private var results: some View {
        Section(trial.run.rawValue) {
            LabeledContent("First keyboard", value: trial.steps.first?.board.rawValue ?? "Unknown")
            LabeledContent("Attempts restarted", value: String(trial.retries))
            Text("Copy the totals before leaving. These short trials are self-reported and repeat the same messages.")
        }
        ForEach(KeyboardTrial.Board.allCases, id: \.self) { board in
            if let totals = trial.totals[board] {
                boardResults(board, totals)
            }
        }
        Section {
            Text("Time includes corrections and Finish. Final errors count missing, extra and substituted words. Only case and repeated whitespace are ignored.")
            Text("First lift covers the final word on each observed message. Uncounted messages are excluded from correction rates. Compare rates only with equal, complete coverage.")
            Text("Check unexpected earlier changes separately. An unrequested edit by SwipeLab blocks release.")
        }
    }

    private func boardResults(_ board: KeyboardTrial.Board, _ totals: KeyboardTrial.Totals) -> some View {
        Section(board.rawValue) {
            Group {
                LabeledContent("Total time", value: "\(number(totals.seconds)) s")
                LabeledContent("Final word errors", value: "\(totals.edits) in \(totals.words) words")
                LabeledContent("Errors per 100", value: number(totals.errorsPer100))
                LabeledContent("Correct at first lift", value: totals.observedTargets > 0
                               ? "\(totals.firstHits) of \(totals.observedTargets)"
                               : "Unmeasured")
                LabeledContent("Unobserved targets", value: String(totals.sentences - totals.observedTargets))
            }
            Group {
                LabeledContent("Correction actions per 100", value: number(totals.actionsPer100))
                LabeledContent("Words with counts", value: "\(totals.countedWords) of \(totals.words)")
                if totals.countedWords > 0 {
                    LabeledContent("Correction actions", value: String(totals.actions))
                    LabeledContent("Words repaired", value: String(totals.repairedWords))
                    LabeledContent("Words typed by tap", value: String(totals.spelled))
                }
            }
            Group {
                LabeledContent("Messages with earlier changes", value: String(totals.earlierChanges))
                LabeledContent("Unsure about earlier changes", value: String(totals.uncertainChanges))
                LabeledContent("Mean finger effort", value: rating(totals.fingers))
                LabeledContent("Mean grip effort", value: rating(totals.grip))
            }
        }
    }

    private func clearAttempt() {
        focused = false
        entry = ""
        report = KeyboardTrial.Report()
        trial.retry()
    }

    private func reset() {
        clearAttempt()
        trial = KeyboardTrial()
    }
}
