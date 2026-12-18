// SPDX-License-Identifier: Apache-2.0
import Foundation

let a = UUID()
let b = UUID()
let editor = SwipeEditor()
let words = PersonalVocabulary(invalidate: editor.cancel)
let here = SwipeEditor.Anchor(document: a, hasText: true, selection: nil, before: "Meet", after: " later")!
func spell(_ word: String) {
    for letter in word { words.type(String(letter)) }
}
func start(_ instant: Bool) -> UUID {
    editor.begin(at: here, instant: instant, shifted: false)
    return editor.lift(at: here)!.token
}
func reject(_ inserted: String) { fatalError("Unexpected editor operation") }

precondition(!words.enabled && !words.open(nil))
precondition(words.editLabel == "Enable personal words for this field" && words.editValue == "Off")
spell("Qivora")
precondition(!words.add() && words.payload.isEmpty)
let stale = start(false)
precondition(editor.complete(stale, words: ["meet"], at: here, insert: reject) == .choices(["meet"]))
precondition(words.open(a))
precondition(editor.choose(stale, word: "meet", at: here, insert: reject) == .ignored)
precondition(words.editLabel == "Finish editing personal words")
spell("Qivora")
precondition(words.draft == "Qivora" && words.payload.isEmpty)
precondition(words.add() && words.payload == "Qivora")
precondition(words.editValue == "1 of 32 words")
words.close()
precondition(words.editLabel == "Edit personal words")
let pick = start(false)
precondition(editor.complete(pick, words: ["Qivora"], at: here, insert: reject) == .choices(["Qivora"]))
precondition(words.removeCandidate("qivora"))
precondition(editor.choose(pick, word: "Qivora", at: here, insert: reject) == .ignored)
precondition(words.payload.isEmpty)
precondition(words.open(a))
spell("Qivora")
precondition(words.add())
spell("QIVORA")
precondition(!words.add() && words.remove() && words.payload.isEmpty)
print("PASS Personal P01 explicit add/remove, stale choices and VoiceOver labels")

for boundary in [Optional(b), nil, Optional(a)] {
    precondition(words.open(a))
    spell("Qivora")
    precondition(words.add())
    words.close()
    let old = start(true)
    if boundary == a { words.reset() }
    else { precondition(!words.sync(boundary)) }
    precondition(!words.enabled && words.payload.isEmpty && words.editValue == "Off")
    precondition(editor.complete(old, words: ["Qivora"], at: here, insert: reject) == .ignored)
    precondition(!words.removeCandidate("Qivora"))
    precondition(words.open(a))
    spell("Draft")
    precondition(!words.sync(nil) && words.draft.isEmpty && !words.editing)
}
print("PASS Personal P02 field switch, unavailable state, revocation and late Instant result")

precondition(words.open(a))
for c in ["q", "é", "0", " ", "Q"] { words.type(c) }
precondition(words.draft == "qQ" && !words.add())
words.backspace()
words.backspace()
for i in 0..<32 {
    spell("Zb" + String(UnicodeScalar(97 + i / 26)!) + String(UnicodeScalar(97 + i % 26)!))
    precondition(words.add())
}
spell("Zbaa")
precondition(!words.add() && words.entries.count == 32)
precondition(words.remove())
spell(String(repeating: "x", count: 23) + "ab")
precondition(words.draft.count == 25 && !words.add())
words.backspace()
precondition(words.draft.count == 24 && words.add() && words.entries.count == 32)
words.reset()
precondition(words.entries.isEmpty && words.draft.isEmpty && !words.editing)
print("PASS Personal P03 ASCII, single-key paths, capacity, duplicate and length limits")

func allows(_ secure: Bool? = false, standard: Bool = true, correction: Bool = true,
            spelling: Bool = true, marked: Bool = false) -> Bool {
    PersonalVocabulary.allows(secure: secure, standardKeyboard: standard,
        correctionAllowed: correction, spellingAllowed: spelling, markedContentType: marked)
}
precondition(allows() && !allows(true) && !allows(nil))
precondition(!allows(standard: false) && !allows(correction: false))
precondition(!allows(spelling: false) && !allows(marked: true))
print("PASS Personal P04 ineligible traits")
