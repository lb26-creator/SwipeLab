# SwipeLab for Android

This is an experimental English (US) input method and a small practice app. It uses native Kotlin views. A JNI bridge passes normalized touch points and a short text prefix to the shared C++17 engine in the root `core` directory. Keep both directories together.

## Download a CI build

Open [Check native builds](https://github.com/lb26-creator/SwipeLab/actions/workflows/build.yml), choose a successful run, and download `app-debug.apk` under Artifacts. This is a debug build. The ephemeral signing key may differ between runs, so upgrading an existing debug installation can require uninstalling the old copy first.

## Build locally

Use JDK 17, Gradle 8.13, Android SDK Platform 36, Build Tools 35.0.0, NDK 28.2.13676358 and CMake 3.22.1. Install Android tools from Android Studio’s SDK Manager and point `ANDROID_HOME` to the SDK. This source snapshot omits the binary Gradle wrapper. From the `android` directory, run the following with an installed Gradle 8.13 distribution.

```sh
gradle --no-daemon :app:testDebugUnitTest :app:assembleDebug
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

Alternatively, generate a wrapper locally with `gradle wrapper --gradle-version 8.13`, open the `android` directory in Android Studio and run the app. The minimum device API is 26. Replace the placeholder application ID before distribution. If changing the Kotlin package, update the JNI entry point, manifest component names, namespace and settings activity together.

## Editor contract tests

`gradle --no-daemon :app:testDebugUnitTest` runs the JVM tests without an emulator. The service delegates authorization to `SwipeEdits.kt`. The test supplies a delayed ranker and an editor that records each requested insertion. E01–E07 cover Instant, explicit Pick, cursor and field changes, cancellation, duplicate delivery and out-of-order choices. Additional cases check changed prefixes, unknown state, selection and composition across view changes, input restart, connection loss, rejected insertions in both modes and no match.

Both modes recheck the eligible connection, reported cursor and bounded text prefix before acting. An unavailable prefix blocks the swipe. A rejected insert is never retried automatically. The host can still change text between verification and insertion. Validate selection, composition and input callbacks on a device. Ranking remains synchronous. The delayed test double exercises invalidation and does not implement a queue.

## On a test phone or emulator

1. Launch SwipeLab. Use its first button to enable the keyboard in system settings. Return and use the second button to select it. The IME button opens the system keyboard picker.
2. Swipe in the practice field. **Instant** inserts the top candidate once on release. **Pick** waits for a tap on one of up to three suggestions. Tap the mode button to switch. In Pick, Delete first dismisses pending choices.
3. In Pick, hold a suggestion to suppress that word in both modes. A message confirms it. Hold the mode button to restore all words. The suppression list lives in memory for this input service instance, across field changes. Android can end it at any time.
4. Tap letters for literal input, including words missing from the seed vocabulary. Shift applies once. Swipes normally add a leading space after a prior word. Add spaces yourself when switching to individual taps. Use **123** for digits and some symbols.

## Checks before release

- In airplane mode, swipe the displayed sample, add words and punctuation and wait. Earlier words should stay unchanged. Test ordinary sentences about a mother, a rose or a workout too.
- Try swiping a word in Pick and moving the cursor, selecting text, switching apps or dismissing the keyboard. Pending choices should clear. Select a word, hide the keyboard and reopen it with the selection intact. Swipe suggestions should stay disabled until the selection collapses and composition ends.
- Hold a suggestion, repeat its swipe and verify it disappears. Hold the mode button, repeat and verify it returns. Literal taps should always allow that spelling.
- Use synthetic input only. Check password and number fields show **Tap keys only**. Check long messages, rotation, keyboard switching, TalkBack, accidental touches and deletion. Switch back to your everyday keyboard afterward.

## Privacy and limits

The app declares no Internet permission. It has no billing, analytics, text history or persistent dictionary. The swipe path is processed locally. Ordinary text and short or long message fields allow a prefix of up to 128 UTF-16 code units before the cursor. In Pick mode a pending choice briefly holds this prefix so it can be checked again before insertion. The keyboard only attempts ranking for an insertion point in an eligible field. It skips context requests and swipe processing for password variants, other input classes, fields requesting no suggestions or no personalized learning, and unknown editor types. The keyboard must rely on the host reporting its field type and selection correctly. A host may still edit its own text.

The vocabulary, layout and spacing rules are limited. There is no gesture preview, persistent learning or emoji panel. Ranking and prefix reads are synchronous. The context lookup can be slow in some editors. Profile on actual devices before increasing the dictionary size. GitHub Actions builds the debug APK. Accessibility, lifecycle handling and on-device behavior still need hardware validation.
