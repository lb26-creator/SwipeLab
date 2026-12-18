// SPDX-License-Identifier: Apache-2.0
import SwiftUI

@main
struct SwipeLabApp: App {
    var body: some Scene {
        WindowGroup { PracticeView() }
    }
}

private struct PracticeView: View {
    @State private var practice = ""
    @State private var promptIndex = 0
    @FocusState private var focused: Bool

    private let prompts = [
        "Yep, we talked about the opportunity cost of the money and everything else.",
        "Does anyone else have time?",
        "My abs are sore.",
        "Call my mother.",
        "She planted a rose.",
        "Please ask Terri."
    ]

    var body: some View {
        NavigationStack {
            Form {
                Section("Practice") {
                    Text(prompts[promptIndex]).font(.headline)
                    TextEditor(text: $practice)
                        .focused($focused)
                        .autocorrectionDisabled()
                        .textInputAutocapitalization(.sentences)
                        .frame(minHeight: 94)
                        .accessibilityLabel("Practice field")
                    HStack {
                        Button("Clear") { practice = "" }
                            .disabled(practice.isEmpty)
                        Spacer()
                        Button("Next prompt") {
                            promptIndex = (promptIndex + 1) % prompts.count
                        }
                    }
                    .buttonStyle(.borderless)
                }
                Section("Device tests") {
                    NavigationLink("Test predictions") { PredictionLabView() }
                    NavigationLink("Compare keyboards") { KeyboardTrialView() }
                }
                Section("Enable the keyboard") {
                    Text("Leave Full Access off. Both exercises work offline. Use only the sample text.")
                    Text("In Settings, open General › Keyboard › Keyboards › Add New Keyboard and choose SwipeLab.")
                    Text("Return to this field. Hold the globe key and choose SwipeLab.")
                }
                Section("How it works") {
                    Text("Instant normally inserts on lift. Tap Pick once to review the next swipe, or tap Instant to choose every word. Some sensitive first choices always wait for a tap.")
                    Text("In Pick, hold a suggestion to hide it for this keyboard session. Hold Pick or Instant to restore all hidden words.")
                    Text("Use 123 for amounts and punctuation. Tap letters to spell a missing word. The extension works offline. This app keeps practice text in memory only.")
                }
            }
            .navigationTitle("SwipeLab")
            .onDisappear { practice = "" }
            .toolbar {
                ToolbarItem(placement: .navigationBarTrailing) {
                    if focused { Button("Done") { focused = false } }
                }
            }
        }
    }
}
