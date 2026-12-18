# SwipeLab

SwipeLab is an experimental, offline input intelligence engine. The iOS and Android keyboards demonstrate one way to use it. **Use the sentence to choose the current word. Leave the words the writer has already entered alone.**

A host can supply its own candidate list to [kb_rerank](core/rerank.h) or send a gesture to [kb_rank](core/swipe.h). The two paths share context evidence. Only the host can edit text. See the [standalone C example and test protocol](docs/sprint-1.md).

This is a source prototype with 126,720 swipeable US English spellings. No release binaries, accounts, cloud inference, telemetry, payments or analytics. The product name, app IDs and Apache 2.0 licensing choice are provisional until the first public release.

**Testing on an iPhone without a Mac?** Follow the [internal TestFlight setup](docs/testflight.md). The unsigned device artifact cannot be installed directly.

See the [expanded dictionary results, source terms and limitations](docs/expanded-english.md), [previous offline language model](docs/offline-lm.md) and [iPhone comparison trial](docs/device-trial.md). The [SCOWL notice](lexicon/scowl/SCOWL.txt) and [CLINC150 attribution](model/CLINC150.md) apply to their respective data.

## Internal iPhone candidate · 0.1.0 (3)

Start with [Build 3 evaluation and limitations](docs/build-3.md). The development branch builds an unsigned archive. Installation requires a separately authorized [internal upload from main](docs/testflight.md). The earlier TestFlight build 2 used a smaller engine.

- **Test predictions** measures first choices with and without context on the same swipe, using 24 fictional prompts and a standalone ranking API.
- **Compare keyboards** keeps the 29-word check and adds an [80-word paired session](docs/device-trial.md) per keyboard.
- The iPhone extension adds **123**, **#+=**, automatic case where requested and **Pick once**. For a short list of potentially offensive first choices it asks for a tap even in Instant. No candidate is silently replaced.

## What you can try

- **Instant** normally inserts the top match on lift. The keyboard never revisits that word on a later swipe.
- **Pick** lets you choose among up to three matches before inserting anything. Tap the mode button to switch.
- Hold a candidate in Pick to hide it for the session. Hold the mode button to restore the list. Hiding a word never affects literal tap typing.
- If the trace has no suitable match, type the letters manually. For single-letter words, tap the key.

### Why context matters

The test suite synthesizes a single gesture halfway between two ideal paths. Each pair below uses identical coordinates in two different contexts.

| First context | Prediction | Second context | Prediction |
|---|---|---|---|
| Bread | and | I trained my | abs |
| Start of a sentence | yep | Dear | Terri |
| The opportunity cost of the | money | I want to call my | mother |
| Does anyone | else | A red | rose |

These are engineering fixtures. The example phrases are present in the seed data. They demonstrate the mechanism, and say little about accuracy on unseen sentences or a person's thumb movements.

## Get started

| Area | What to run |
|---|---|
| Shared engine | From the repository root, run `make test` with Make, Python 3 and a C++17 compiler. `make sanitize` runs the same engine suite under AddressSanitizer and UndefinedBehaviorSanitizer. |
| iOS | See [iOS setup](ios/README.md) for XcodeGen, Swift, the practice app and the keyboard extension. |
| Android | See [Android setup](android/README.md) for Kotlin, Gradle, CMake, the practice app and input method service. |
| GitHub | Run **Check native builds** manually or push to `build/3-testflight`. It tests the engine, builds the iOS simulator host and device archive, and saves an unsigned IPA and Android debug APK for seven days. Apple signing is a separate manual workflow. |

Keep the directory layout intact. Both mobile clients compile the same [C++ gesture engine](core/swipe.cpp) behind a narrow [C interface](core/swipe.h). The new iPhone host exercise also links the standalone reranker. iOS uses a bridging header. Android uses JNI. Platform code owns editing. The engine only returns candidate words.

## How the experiment works

1. Normalize the three rows to a ten-key-wide QWERTY grid. Resample each gesture into 32 points equally spaced by distance.
2. Search the endpoint index and compare the most plausible spelling paths. Discard impossible paths and vetoed candidates.
3. Adjust the scores using coarse frequency groups and up to eight preceding words with learned associations, topical cues, phrase and grammar hints. Keep at most three results.
4. Insert one result in a single operation if the current mode allows it. A new gesture cannot instruct the engine to edit old text. The host editor can still perform its own changes.

## Limits and next milestone

The wider dictionary increases competition between similar paths. Build 3 adjusts the cost of weak matches and accounts for rounded corners. Single-letter words require taps. The system keyboard has no persistent learning, whole-swipe undo or post-commit candidate strip. One-tap revision and undo are confined to the app’s prediction exercise. [Internal TestFlight upload 2](https://github.com/lb26-creator/SwipeLab/actions/runs/49396343735) used the earlier source revision a1edaa19. It does not contain these changes. Verify installation and behavior separately on hardware.

Next, measure real swipes on fresh phrases, especially familiar words with new competitors. Test explicit personal words before wiring them into the mobile clients. Retain the zero automatic rewrites invariant in every mode. See [product and test plan](docs/plan.md).

## Contributing

Use synthetic phrases for bug reports. Include the OS, device class, mode, intended word, observed result, and when it changed. Please exclude actual messages, screenshots of private conversations, credentials, signing assets and personal swipe recordings. Add a failing test for the mistake and a counterexample where the competing word is correct.

Source in this starter is offered under [Apache License 2.0](LICENSE). New data and models need documented provenance and redistribution terms before inclusion.
