# iPhone comparison

**Question** — How much effort does it take to finish the same fictional messages with English Apple QuickPath and SwipeLab Instant? This whole-keyboard trial includes manual corrections. Use the separate controlled exercise to study contextual ranking on an identical swipe.

## Before starting

Use a signed internal build with the **Paired comparison** button. TestFlight 0.1.0 (2) does not contain this feature. Note the actual build, iPhone, iOS version, language, keyboard settings, hand, grip and orientation separately. Keep Full Access off. Enable airplane mode and disable Wi-Fi. Use the same phone and orientation throughout, with ordinary Apple settings and learned words intact. The comparison field uses system defaults, unlike the practice field.

Open **SwipeLab → Compare keyboards**. Use the initial random choice for the first session. To check the opposite order another time, select the other starting keyboard. Use only the displayed fictional messages. An observer can help count corrections without recording text. Stop on discomfort.

| Session | Each keyboard | Best used for |
|---|---|---|
| Quick check | Four messages, 29 words | Check switching, timing, scoring and accessibility |
| Paired comparison | Eight messages, 80 words | Compare repairs, time, effort and send-ready errors |

The longer set alternates work and personal prompts. The app uses four equal blocks. If Apple starts, type the first half with Apple, the second half with SwipeLab, the first half with SwipeLab, then the second half with Apple. Reverse the keyboards if SwipeLab starts. Each gets half the prompts first and half as repeats. Prompt order is fixed for reproducibility. The second exposure can benefit from familiarity. Keep these prompts out of training, tuning and confirmatory studies.

## Run one session

1. Tap the empty field and choose the requested keyboard using the globe. Check that SwipeLab is in **Instant**. The app cannot verify the keyboard. Prepare before tapping **Start timer**.
2. Type naturally and repair any mistakes. Notice the final word on its first swipe before correcting it. Tap **Finish message** when ready to send. Nothing is sent. The timer includes repairs, review and pressing Finish. It excludes keyboard switching and answering questions.
3. Report whether the final word was correct at first lift. Choose **Unsure** for a missed observation, a skipped target or a target entered directly by tapping. A failed swipe followed by taps counts as an observed miss if you saw the failure. A later change to a committed word is a separate observation.
4. Count each corrective tap, deletion, cursor gesture or replacement swipe as one action. A word that took three deletes and one swipe costs four actions and one repaired word. Count words entered by tapping separately, including repaired words. Exclude Start, Finish and keyboard switches. If you lost count, turn off the counts toggle. At each block boundary rate finger and grip effort from zero to ten separately, or leave unrated.
5. Save and continue. Retry only for an interruption or the wrong keyboard. A restart adds one to the aggregate retry count and excludes that attempt's scores. Keep any safety concern from an interrupted attempt separately. Repeat unexpected earlier changes with the fictional example in Notes to isolate editor behavior. An unauthorized edit by SwipeLab blocks release.
6. Copy only the aggregate results before leaving. Report any session stopped early as incomplete, including why it stopped. Restore your usual connectivity and keyboard after testing.

## Read the results

- **Corrections** divide all reported corrective actions by intended words in counted messages and multiply by 100. Check the denominator. A missing count excludes that message from these counts, never from final errors or time. Compare rates only on complete sessions with all messages counted. A zero Apple baseline cannot demonstrate a relative reduction.
- **Final errors** count minimum word insertions, omissions and substitutions. Case and whitespace differences are ignored. Punctuation is significant. The error denominator is all intended words. Check critical meaning changes separately with an observer, including any omitted negation.
- **First lift** is a writer-reported diagnostic on at most eight final words per keyboard. The app shows observed hits, the number observed and unobserved targets. The observed subset can differ across keyboards. It cannot establish all-word recognition accuracy.
- **Earlier changes** count messages with an observed change to a previously entered word, with unknowns separate. The app cannot attribute the change. Finger and grip scores are averages of rated blocks only, with counts shown. Neither a good time nor a low final error count rules out excessive corrections.

Only the active field, synthetic schedule, pending numbers and aggregate scores are held by this trial in memory. Finish clears the editable field. Backgrounding discards a timed entry. Reset and leaving clear the trial. There is no transcript, per-key log, network upload or persistent trial history. The host cannot inspect the data handling of another keyboard. This short test does not replace the qualified multi-day comparison.

## Verification

From the repository root on macOS, run the same scoring check as CI.

~~~sh
mkdir -p build
swiftc -swift-version 5 ios/Host/KeyboardTrial.swift ios/Tests/Comparison/main.swift -o build/comparison-tests
./build/comparison-tests
~~~

On hardware verify both starting choices, keyboard focus at timer start, missing observations, retry after backgrounding, Reset, back navigation, large text and VoiceOver. Test the earlier-change warning with fictional data. Check that effort selections stay on the active trial, that results remain readable, and that no prior field content appears after leaving or resetting.
