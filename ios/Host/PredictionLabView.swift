// SPDX-License-Identifier: Apache-2.0
import SwiftUI

// Same letter geometry as the extension. No document proxy, keyboard switch,
// shared container or text history. Each gesture is used for one prompt only.
private struct ExerciseBoard: UIViewRepresentable {
    let submit: ([Float]) -> Void
    let tapped: () -> Void

    func makeUIView(context: Context) -> LetterBoard { LetterBoard(frame: .zero) }
    func updateUIView(_ board: LetterBoard, context: Context) {
        board.onSwipe = submit
        board.onTap = { _ in tapped() }
    }
    static func dismantleUIView(_ board: LetterBoard, coordinator: ()) {
        board.onSwipe = nil
        board.onTap = nil
        board.cancelPan()
    }
}

private struct ProbeScore {
    let count: Int
    let control: Int
    let context: Int
    let choices: [String]
    let milliseconds: Double

    static func evaluate(_ points: [Float], item: PredictionTrial.TaskWord) -> ProbeScore? {
        guard (4...2048).contains(points.count), points.count.isMultiple(of: 2) else { return nil }
        let n = Int32(points.count / 2)
        return points.withUnsafeBufferPointer { xy in
            item.prefix.withCString { prefix in
                var buffer = [CChar](repeating: 0, count: 256)
                let start = DispatchTime.now().uptimeNanoseconds
                let size = buffer.withUnsafeMutableBufferPointer { dst in
                    kb_rank(xy.baseAddress!, n, prefix, dst.baseAddress!, Int32(dst.count))
                }
                let elapsed = Double(DispatchTime.now().uptimeNanoseconds - start) / 1_000_000
                let choices = String(cString: buffer).split(separator: "\n").map { String($0) }
                guard size >= 0, size <= 3, choices.count == Int(size) else { return nil }
                var rank = kb_diagnostic()
                let ok = item.target.withCString {
                    kb_diagnose(xy.baseAddress!, n, prefix, $0, &rank)
                }
                guard ok == 1 else { return nil }
                return ProbeScore(count: Int(rank.count), control: Int(rank.control_rank),
                                  context: Int(rank.context_rank), choices: choices,
                                  milliseconds: elapsed)
            }
        }
    }
}

struct PredictionLabView: View {
    @Environment(\.scenePhase) private var scenePhase
    @Environment(\.verticalSizeClass) private var sizeClass
    @State private var trial = PredictionTrial()
    @State private var scoring: UUID?
    @State private var hint = false
    @State private var confirmReset = false

    var body: some View {
        Group {
            if trial.order.isEmpty {
                intro
            } else if let item = trial.current {
                exercise(item, id: trial.token)
            } else {
                summary
            }
        }
        .navigationTitle("Test predictions")
        .navigationBarTitleDisplayMode(.inline)
        .toolbar {
            ToolbarItem(placement: .navigationBarTrailing) {
                if !trial.order.isEmpty {
                    Button("Reset") { confirmReset = true }
                }
            }
        }
        .confirmationDialog("Clear this session?", isPresented: $confirmReset, titleVisibility: .visible) {
            Button("Clear results", role: .destructive) { reset() }
        }
        .onChange(of: scenePhase) { phase in
            if phase != .active {
                scoring = nil
                trial.interrupt()
                hint = false
            }
        }
        .onDisappear { reset() }
    }

    private var intro: some View {
        Form {
            Section("One swipe, two rankings") {
                Text("Swipe just the highlighted word on the built-in letter pad. Use your usual grip. Each of the 24 swipes counts once.")
                Text("The same list of up to 32 words is scored with and without the sentence. The keyboard’s own top three are checked separately.")
            }
            Section("Your privacy") {
                Text("No keyboard setup needed. Only fictional prompts are used. Swipes are discarded after scoring. Totals disappear when you leave or reset.")
                Text("Stop whenever you need a break. You can end early and see partial results.")
            }
            Button("Begin exercise") {
                DispatchQueue.global(qos: .userInitiated).async { _ = kb_prepare() }
                trial.begin()
            }
        }
    }

    private func exercise(_ item: PredictionTrial.TaskWord, id: UUID) -> some View {
        VStack(spacing: 0) {
            ScrollView {
                VStack(alignment: .leading, spacing: 14) {
                    ProgressView(value: Double(trial.index), total: Double(trial.order.count))
                        .accessibilityLabel("Exercise progress")
                    HStack {
                        Text("Word \(trial.index + 1) of \(trial.order.count)").monospacedDigit()
                        Spacer()
                        Button("End early") {
                            guard trial.token == id else { return }
                            scoring = nil
                            trial.end()
                        }
                        .disabled(scoring != nil)
                    }
                    .font(.subheadline)
                    Text("Swipe only the blue word").font(.callout).foregroundStyle(.secondary)
                    (Text(item.prefix) + Text(item.target).foregroundColor(.blue).bold())
                        .font(.title2)
                        .accessibilityLabel("Swipe \(item.target). Example: \(item.prefix)\(item.target)")
                    if let p = trial.preview {
                        review(p, item: item)
                    } else if scoring != nil {
                        ProgressView("Checking predictions")
                    } else if hint {
                        Text("Slide across two or more keys, then lift.").foregroundStyle(.secondary)
                    }
                }
                .frame(maxWidth: .infinity, alignment: .leading)
                .padding()
            }
            if let preview = trial.preview {
                Button(trial.index + 1 == trial.order.count ? "View results" : "Next word") {
                    trial.advance(preview.token)
                    hint = false
                }
                .buttonStyle(.borderedProminent).controlSize(.large).padding()
            } else {
                ExerciseBoard(submit: { submit($0, item: item, id: id) }, tapped: { hint = true })
                    .id(id)
                    .frame(height: sizeClass == .compact ? 129 : 171)
                    .padding(.horizontal, 3).padding(.vertical, 6)
                    .background(Color(uiColor: .secondarySystemBackground))
                    .allowsHitTesting(scoring == nil && scenePhase == .active)
            }
        }
    }

    @ViewBuilder private func review(_ preview: PredictionTrial.Preview, item: PredictionTrial.TaskWord) -> some View {
        Divider()
        Text("Practice preview").font(.subheadline).foregroundStyle(.secondary)
        Text(item.prefix + (preview.word ?? "___")).font(.title3).bold()
        if preview.edited {
            Text("Only this preview changed. Your first choice is already scored.")
        } else if preview.options.isEmpty {
            Text("No match. This counts as a miss.")
        } else {
            Text("Tap an alternative or undo the last word. The first result stays scored.")
                .font(.callout).foregroundStyle(.secondary)
            ForEach(Array(preview.options.dropFirst()), id: \.self) { word in
                Button("Use \(word)") { trial.choose(word, id: preview.token) }
                    .buttonStyle(.bordered).controlSize(.large)
            }
            Button("Undo last word") { trial.choose(nil, id: preview.token) }.controlSize(.large)
        }
    }

    private func submit(_ points: [Float], item: PredictionTrial.TaskWord, id: UUID) {
        guard scoring == nil, trial.token == id, trial.preview == nil, scenePhase == .active else { return }
        scoring = id
        hint = false
        DispatchQueue.global(qos: .userInitiated).async {
            let result = ProbeScore.evaluate(points, item: item)
            DispatchQueue.main.async {
                guard scoring == id, trial.token == id, scenePhase == .active else { return }
                scoring = nil
                guard let result = result else {
                    trial.reject(id)
                    hint = true
                    return
                }
                trial.record(id, count: result.count, control: result.control, context: result.context,
                             choices: result.choices, milliseconds: result.milliseconds)
            }
        }
    }

    private var summary: some View {
        Form {
            Section {
                Text("\(trial.total.attempts) of \(trial.order.count) scored").font(.title2.bold())
                Text("Totals are temporary. Note them before leaving. Counts include missing targets.")
                LabeledContent("Invalid attempts", value: String(trial.invalid))
                LabeledContent("Preview changes", value: String(trial.corrections))
                LabeledContent("Undos", value: String(trial.undos))
            }
            group("All words", trial.total)
            group("Familiar examples", trial.familiar)
            group("Other examples", trial.other)
            Section {
                Text("The first four rows compare identical candidate lists. Missing includes empty lists. Keyboard results use the gesture engine directly. Time measures that ranking call only, including any first-use setup.")
                Text("Use Compare keyboards to measure actual typing and repairs.")
            }
        }
    }

    private func group(_ title: String, _ c: PredictionTrial.Counts) -> some View {
        Section("\(title) · \(c.attempts) swipes") {
            LabeledContent("First without context", value: String(c.baseFirst))
            LabeledContent("First with context", value: String(c.contextFirst))
            LabeledContent("Top 3 without context", value: String(c.baseThree))
            LabeledContent("Top 3 with context", value: String(c.contextThree))
            LabeledContent("Fixes / new errors", value: "\(c.fixes) / \(c.harms)")
            LabeledContent("Missing / empty", value: "\(c.absent) / \(c.empty)")
            LabeledContent("Keyboard first / top 3", value: "\(c.keyboardFirst) / \(c.keyboardThree)")
            LabeledContent("Ranking time, 95th percentile", value: c.p95)
        }
    }

    private func reset() {
        scoring = nil
        trial = PredictionTrial()
        hint = false
    }
}
