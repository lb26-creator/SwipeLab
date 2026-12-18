# SwipeLab 0.1.0 (3) · Internal evaluation

**Decision this build can inform** — Does adding sentence context improve the first choice on a real swipe when the available spellings stay the same? Separately, does the complete keyboard make a message easier to finish? These require two different tests.

## First iPhone session

Verify the installed version in TestFlight. Use only the sample text. Keep Full Access off, turn on airplane mode and turn Wi-Fi off. Keep your normal keyboard available. Stop if uncomfortable.

1. **Test predictions** in the app. Swipe just the blue word on the letter pad. All 24 prompts use the same pad as the extension. The app runs the gesture engine and a separate comparison. Only the current fictional preview can be changed by tapping a replacement or Undo. Neither action changes the initial score. End early if needed. Note the totals before leaving.
2. **Check editing** with the installed keyboard. In the practice field enter “Call my mother” followed by more words. Watch for any change to earlier text. Try Pick once on the next uncertain word. Move the cursor before choosing. The old option must disappear. Try a second field, rotation, literal taps, sentence starts and $8.50. Repeat unexpected behavior in a fresh Notes body. A keyboard-initiated edit to earlier text without an explicit user action blocks release.
3. **Compare keyboards** using the [29-word check](device-trial.md) for each keyboard. When comfortable, use the 80-word paired run on another session. Keep the ordinary Apple settings. Record hand effort, individual correction actions, time, tap fallback and final errors. Do not compare personal messages or send any text.

Keep only totals and the build, device, OS, keyboard settings, hand and orientation. Both exercises discard their results on leaving. No screenshot, raw coordinates, message log, clipboard or contact import is needed. Record any interruption or unavailable measurement.

## Interpreting the two rankings

The practice target is never a model input. It is used only to locate the correct word after scoring. An optional C entry point obtains up to 32 candidates ranked by gesture and word prior. It passes identical candidates and nonnegative cost differences to [kb_rerank](../core/rerank.h), once with NULL context and once with the scripted prefix. Empty text represents a known sentence start. Missing targets count as misses on both sides. A fix turns a wrong leader into the target. A harm displaces a correct leader. Empty lists are a subset of missing targets. Invalid traces are counted separately.

The ordinary keyboard applies contextual evidence and shape limits before selecting its three results. It can make different decisions from this bounded standalone test. Ranking time is the elapsed time for the ordinary engine call, rounded up to the millisecond for an aggregate histogram. It excludes screen updates and the second diagnostic. The app pad cannot establish full extension latency, verification of host behavior or superiority over another product.

The companion test is linked only into the iPhone app. The iPhone extension and Android keyboard share the new recognizer. The standalone host interface still accepts 1–64 prefiltered entries and needs no keyboard UI. A partner can evaluate it on its own candidates. Its own cost scale and existing contextual model may change the benefit.

## Regression evidence

The candidate keeps the expanded 126,720 spellings and the same 1,814-word model. It penalizes weak matches from added vocabulary as the swipe gets noisier. The number of learned continuations offers a limited proxy for frequency. It also compares nearby samples for imperfect turns on longer words, retaining the index lower bound. No training text or weights changed. The gesture benchmark gained paired output and a new declared source hash. Its stimuli and noise generator are unchanged.

Linux C++17, identical synthetic paths against [December 17 expanded English](https://github.com/lb26-creator/SwipeLab/tree/26d6a41b408d578a4ae7fc28b6c07fc86e782094). Numbers are first-choice hits unless noted.

| Exercise | Previous | Build 3 | Fixes | New errors |
|---|---:|---:|---:|---:|
| Familiar noisy, 2,496 | 1,924 | 1,940 | 30 | 14 |
| Ambiguous, 390 | 215 | 216 | 1 | 0 |
| Development messages, 1,768 | 1,630 | 1,640 | 14 | 4 |
| Second message set, 1,440 | 1,299 | 1,299 | 3 | 3 |

Familiar top-three misses fell from 113 to 92. The older 443-word control missed 52 on the same test. The second message set gained three first choices on existing words and lost three on added words. The two broad top-three counts changed from 1,745 to 1,745 and from 1,421 to 1,425. These public prompts have been used during development. Repeated synthetic paths are correlated. Keep them out of future independent studies.

On the same 2,496 difficult swipes with the **Build 3 shortlist held fixed**, standalone context increased first-choice hits from 1,828 to 1,940, with 123 fixes, 11 new errors and one missing target. This compares context off and on inside Build 3. It is a different comparison from upgrading the recognizer.

## Scope and checks

- On iOS, eight exact first-choice spellings require explicit selection, even in Instant. The original alternatives and literal typing remain available. In 2,000 targeted synthetic stress cases this policy would prompt 64 times, up from 54 on the previous engine. It does not cover every unwanted suggestion or implement Android policy.
- In an external app, Pick once reviews a word before insertion. Post-insertion delete-and-replace is deliberately absent. The app exercise owns its preview and can revise only that slot. Hardware checks for field changes, stale choices, accessibility and host behavior are outstanding.
- [Personal word controls](ios-personal-vocabulary.md) are compiled only for a separate opt-in simulator check. The default iPhone build leaves them off. No change to training data, privacy permissions or signing secrets is required.
- Before wider use, verify vocabulary rights and notices, device latency and memory, and consent and editing behavior. Independent validation, sustained use and commercial outcomes remain open.

From a clean Linux checkout with history containing the base revision, run the following commands. Use a Mac or the native workflow for Swift and iOS verification.

~~~sh
make test
make check-reference
make sanitize
python3 tools/compare_build3.py
python3 tools/check_choice_risk.py
~~~

For internal distribution follow the [manual release procedure](testflight.md). The unsigned archive is a verification artifact. It cannot be installed directly.
