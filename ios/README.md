# SwipeLab for iOS

A local prototype for iPhone and iPad, with an iOS 16 deployment target. The containing app offers setup steps, prompts and a practice field. The keyboard extension draws its own keys and calls the shared C++ engine through a C header. It requests no Full Access. It has no network client, analytics, text log, shared container or purchase flow.

## Use GitHub Actions without a Mac

Follow [the internal TestFlight guide](../docs/testflight.md). Both the host and the extension need signing. The normal check builds an unsigned device archive and verifies the embedded keyboard. The **Internal TestFlight** workflow only runs manually on main.

## Build on a Mac

Install Xcode and [XcodeGen](https://github.com/yonaskolb/XcodeGen). Use the entire repository so the parent directory contains `core/swipe.h` and `core/swipe.cpp`. Run these commands from `ios`.

```sh
xcodegen generate
xcodebuild -project SwipeLab.xcodeproj -scheme SwipeLab -configuration Debug \
  -destination 'generic/platform=iOS Simulator' CODE_SIGNING_ALLOWED=NO build
```

For local testing on a different developer team, change `SWIPELAB_ID` in `project.yml` to your own reverse-DNS identifier, run `xcodegen generate` again, then open `SwipeLab.xcodeproj`. The extension uses the parent ID with `.keyboard` appended. In Xcode choose your team on both targets. Run the SwipeLab scheme on the phone. Keep signing credentials local. Regeneration overwrites edits to the generated project.

## Try it

1. In Settings, open General › Keyboard › Keyboards › Add New Keyboard and choose SwipeLab. If using a simulator, disconnect its simulated hardware keyboard if needed.
2. In SwipeLab, focus the practice field and hold the globe key to select the keyboard. iOS may provide the globe below the keyboard.
3. In **Instant**, swipe a word and lift your finger. The first available match is inserted once. For a flagged first choice, Instant shows the original suggestions and waits for an explicit tap. Tap **Instant** to enter **Pick** mode. Now each swipe shows up to three candidates. Tap one to commit, or swipe again to discard the pending choices. Delete dismisses an open choice before it deletes a character.
4. In Instant, tap **Pick once** before swiping an uncertain word. Tap the intended candidate to insert it once. The next swipe returns to Instant. Cancel, Delete, moving the cursor or changing fields dismisses the choice. The extension cannot atomically replace an earlier insertion through the document proxy, so alternatives are offered before committing.
5. Tap individual letters to enter unsupported words. Shift overrides the automatic case for the next letter or word. Ordinary text fields can request sentence, word or full capitalization. Email and URL fields stay literal. Swiped words add a leading space when appropriate. Add a space yourself before switching to tap typing.
6. Tap **123** for numbers, currency and punctuation. Tap **#+=** for more symbols. **ABC**, space, return and apostrophe take you back to letters. To enter a decimal amount use **123** and tap the dollar sign, digits and decimal point without leaving the page.

## Hide unwanted suggestions

In Pick mode, **hold a suggestion** to hide that word in both modes for the rest of the visible keyboard session. The choice row closes and a short message confirms the action. Swipe again for fresh suggestions. You can always tap individual letters to spell a hidden word. **Hold Pick or Instant** to restore every hidden word without switching modes. VoiceOver exposes **Hide** on each suggestion and **Restore hidden words** on the mode button.

The case-insensitive list lives only in the keyboard extension's memory. It clears when the keyboard view disappears, including when switching keyboards. No text is added or removed by hiding or restoring a word.

## Test edit decisions without a keyboard

From the repository root on a Mac with the Swift compiler, run

```sh
mkdir -p build
swiftc -swift-version 5 ios/Keyboard/ChoicePolicy.swift ios/Keyboard/SwipeEditor.swift ios/Tests/main.swift -o build/ios-editor-tests
./build/ios-editor-tests
```

The test host records each insertion and the resulting text. A delayed ranker exercises duplicate callbacks, out-of-order Pick results and stale buttons against the same Swift adapter the extension uses. This test needs no signing, UIKit, model or phone.

SwipeLab checks a document identifier, the byte lengths of the context the proxy exposes and the exact UTF-8 bytes of bounded text on both sides of the cursor. If text is selected or the proxy reports a nonempty field without visible context, use literal entry instead. An empty field can have no surrounding context. A proxy can truncate both sides to identical windows in repeated text. Selection callbacks remain necessary, and the proxy does not give the extension an atomic edit transaction. Keep the hardware checks below to catch differences in how host apps report changes.

## Device checks

- Try the practice prompts. Compare the first choice across repeated swipes. Try contexts where **abs**, **mother**, **rose** and **Terri** are correct too. Record only synthetic examples.
- Swipe a word, add more words and punctuation, then wait. Confirm earlier characters remain intact. Repeat in Notes and compare with the practice field. A host app can make its own edits.
- In Pick mode, swipe a word and move the cursor or change fields before choosing. Old choices should disappear. A swipe over a selection must leave selected text intact. Direct taps follow the host's normal insertion and selection rules.
- In Pick, enter “Please ask” and swipe “Terri”. Hold the Terri suggestion. Confirm nothing is inserted on release. Swipe the word again and check that it is absent. Try Instant too. Hold the mode button and verify the mode stays unchanged and the word is available again. Repeat with VoiceOver and by dismissing and reopening the keyboard.
- In a blank field with sentence capitalization, swipe two sentences separated by a period. Verify the initial capitals, manual Shift override and immediate Pick once selection. Test the same action with the cursor moved before choosing. The original text should remain intact.
- Enter `$8.50`, `12/18/26`, `we're` and `a+b_test@example.com`. Check that 123 and #+= work in both orientations and that dragging on numbers never inserts a predicted word.
- Test rotation, VoiceOver labels, the globe key, Shift, explicit delete and return. Verify basic input works in airplane mode. Secure fields and some apps use the system keyboard.

## Scope

The [expanded dictionary](../docs/expanded-english.md) and [comparison trial](../docs/device-trial.md) are experimental. The host may provide limited or no preceding text. Candidate ranking is synchronous and should be profiled on real devices. SwipeLab has an English letter layout and two pages of tap-only punctuation, numbers and symbols. Use the system keyboard for emoji. Mode choices last for the current extension instance. No user dictionary or adaptive training is present. The device archive compiles on GitHub-hosted macOS. Signing and real typing behavior still need confirmation on the intended Apple team and device.
