# iPhone comparison

Open **SwipeLab → Compare keyboards**. Use English Apple QuickPath and **SwipeLab Instant** in the same app and orientation. Keep Full Access off. Keep your normal Apple settings. The comparison field uses the system defaults, unlike the original practice field where autocorrection is disabled.

1. Begin a comparison. Tap the empty field, select the requested keyboard with the globe and verify the mode. SwipeLab cannot detect your choice.
2. Tap **Start timer**, then type the displayed fictional sentence. Correct it as you normally would. Use taps when swiping fails. Tap **Finish message** when you would be ready to send.
3. Report how many words you repaired, how many you entered with taps and whether an earlier word changed without your input. A repaired word typed with taps counts in both categories. Do not count the keyboard switch or the Finish button. Retry an interrupted attempt or a wrong keyboard selection.
4. Repeat through eight messages. Record the aggregate results before leaving. Reset clears the trial. If an earlier word changed on its own, repeat that fictional case separately in Notes to help isolate host behavior.

Each keyboard gets the same four messages and 29 intended words. A random first keyboard and shuffled prompts balance first and repeated exposure within a session. Timing includes repairs and pressing Finish. Final errors use minimum word insertions, deletions and substitutions after normalizing case and whitespace. Punctuation remains significant. A low final error count may hide substantial correction effort, so compare repairs and elapsed time alongside errors.

The host keeps only the active field, synthetic schedule and scores in memory. Finishing clears the field. Backgrounding discards an unfinished entry. There is no automatic keyboard detection, per-keystroke log, upload, persistent history or measurement of first-choice accuracy. These short fictional trials are intended for product testing. Results can vary with familiarity, device settings and fatigue.

## Check the scoring logic

Run these commands on a Mac from the repository root.

~~~sh
mkdir -p build
swiftc -swift-version 5 ios/Host/KeyboardTrial.swift ios/Tests/Comparison/main.swift -o build/comparison-tests
./build/comparison-tests
~~~

On a device, also verify the globe switch, field focus while starting the timer, retry after switching apps, Reset, the back button and large text accessibility settings.
