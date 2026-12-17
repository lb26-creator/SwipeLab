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
3. In **Instant**, swipe a word and lift your finger. The first available match is inserted once. Tap **Instant** to enter **Pick** mode. Now each swipe shows up to three candidates. Tap one to commit, or swipe again to discard the pending choices. Delete dismisses an open choice before it deletes a character.
4. Tap individual letters to enter unsupported words. Shift capitalizes the next letter or first letter of a chosen word. Shift also changes period to question mark and comma to apostrophe. Swiped words add a leading space when appropriate. Tapped letters insert literally, so add a space before switching to tap typing.

## Hide unwanted suggestions

In Pick mode, **hold a suggestion** to hide that word in both modes for the rest of the visible keyboard session. The choice row closes and a short message confirms the action. Swipe again for fresh suggestions. You can always tap individual letters to spell a hidden word. **Hold Pick or Instant** to restore every hidden word without switching modes. VoiceOver exposes **Hide** on each suggestion and **Restore hidden words** on the mode button.

The case-insensitive list lives only in the keyboard extension's memory. It clears when the keyboard view disappears, including when switching keyboards. No text is added or removed by hiding or restoring a word.

## Test edit decisions without a keyboard

From the repository root on a Mac with the Swift compiler, run

```sh
mkdir -p build
swiftc -swift-version 5 ios/Keyboard/SwipeEditor.swift ios/Tests/main.swift -o build/ios-editor-tests
./build/ios-editor-tests
```

The test host records each insertion and the resulting text. A delayed ranker exercises duplicate callbacks, out-of-order Pick results and stale buttons against the same Swift adapter the extension uses. This test needs no signing, UIKit, model or phone.

SwipeLab checks a document identifier, the byte lengths of the context the proxy exposes and the exact UTF-8 bytes of bounded text on both sides of the cursor. If text is selected or the proxy reports a nonempty field without visible context, use literal entry instead. An empty field can have no surrounding context. A proxy can truncate both sides to identical windows in repeated text. Selection callbacks remain necessary, and the proxy does not give the extension an atomic edit transaction. Keep the hardware checks below to catch differences in how host apps report changes.

## Device checks

- Try the practice prompts. Compare the first choice across repeated swipes. Try contexts where **abs**, **mother**, **rose** and **Terri** are correct too. Record only synthetic examples.
- Swipe a word, add more words and punctuation, then wait. Confirm earlier characters remain intact. Repeat in Notes and compare with the practice field. A host app can make its own edits.
- In Pick mode, swipe a word and move the cursor or change fields before choosing. Old choices should disappear. A swipe over a selection must leave selected text intact. Direct taps follow the host's normal insertion and selection rules.
- In Pick, enter “Please ask” and swipe “Terri”. Hold the Terri suggestion. Confirm nothing is inserted on release. Swipe the word again and check that it is absent. Try Instant too. Hold the mode button and verify the mode stays unchanged and the word is available again. Repeat with VoiceOver and by dismissing and reopening the keyboard.
- Test rotation, VoiceOver labels, the globe key, Shift, explicit delete and return. Verify basic input works in airplane mode. Secure fields and some apps use the system keyboard.

## Scope

The [expanded dictionary](../docs/expanded-english.md) and [comparison trial](../docs/device-trial.md) are experimental. The host may provide limited or no preceding text. Candidate ranking is synchronous and should be profiled on real devices. SwipeLab currently has one English letter layout, limited punctuation and no numeric or emoji layout. Mode choices last for the current extension instance. No user dictionary or adaptive training is present. The device archive compiles on GitHub-hosted macOS. Signing and real typing behavior still need confirmation on the intended Apple team and device.
