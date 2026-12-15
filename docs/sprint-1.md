# Sprint 1 · Reproduce the engine without the keyboards

A host that already recognizes gestures can pass its own shortlist and relative costs through the [C interface](../core/rerank.h). Positions in the returned order refer back to the host's spellings. The shared scorer consults the same handwritten English context as the touch recognizer. No input method, coordinate data or editor API is linked into the example.

## Try a different host

From the repository root on Linux or macOS with a C11 and C++17 toolchain, run

```sh
mkdir -p build
cc -std=c11 -Wall -Wextra -Icore -c examples/host.c -o build/host.o
c++ -std=c++17 -O2 -Icore core/rerank.cpp build/host.o -o build/host
./build/host
```

[The caller](../examples/host.c) slightly favors “money” over “mother.” Passing no context preserves that choice. “The opportunity cost of the” also favors “money.” With “I want to call my” the same shortlist favors “mother.” A stronger host preference can outweigh the context evidence. Both phrases occur in the seed examples. This demonstrates interoperability only.

- The caller supplies 1–64 allowed candidates. Lower costs are better. Ties retain host order. A null prefix disables context and an empty prefix represents a known sentence start. The host must send valid UTF-8 for the entire prefix and every candidate, including candidates beyond the display limit. Invalid input returns zero and leaves the output unchanged. Unknown words remain eligible. The prototype matches English ASCII words and gives no special boost to unrecognized forms.
- A host must decide which candidates may be shown, scale its own costs and handle fallback on error. The seed adjustment is a heuristic. It has no calibrated probability, personalization or automatic insertion policy.
- For an eventual comparative study, freeze the host list per gesture. Compare host-only and reranked order using unseen, consented tasks. Count missing intended candidates separately. If a host cannot expose its shortlist, compare end-to-end behavior only. The demo cannot intercept or modify the system keyboard.

The [standalone tests](../tests/rerank.cpp) preserve known mistakes as well as successes. On a constructed shortlist, the sentence-start adjustment promotes “this” over “does.” With a second list, “save the” promotes “money” from fourth but “spend my” incorrectly favors “mother.” These are examples of first-choice ranking. A later change to a committed word is a separate editing failure. Keep both kinds of observations separate when testing on hardware.

## Reproduce the tests

```sh
make check-inputs
make test
make check-reference
make sanitize
```

[The fixture guide](../tests/fixtures/README.md) explains the 460 ordered cases and the intentionally failing comparison. CI selects GNU C++ 13 on Ubuntu 24.04 and logs the actual version. Keep old fixtures when testing a different lexicon. Python 3 checks the [input lock](../lexicon/sources.lock) and accompanying documents when running the test, reference and sanitizer targets. The [source register](../lexicon/README.md) records outstanding reviews.

Both mobile clients keep production ranking synchronous. Their native tests use delayed fake results against the same editor adapters used by the keyboards. Inspect requested edits in addition to the final document.

| ID | Scenario | Expected operations |
|---|---|---|
| E01 | Current Instant lift | Insert one result once |
| E02 | Pick | No edit until a current choice, then one insertion |
| E03 | Cursor movement | No stale edit |
| E04 | Another field with the same text | No cross-field choice or insertion |
| E05 | Cancel | No late insertion |
| E06 | Duplicate completion | At most one insertion including reentrant delivery |
| E07 | Older Pick finishes last | Preserve the newer choices and reject stale input |

On macOS, run the Swift adapter tests from the repository root.

```sh
mkdir -p build
swiftc -swift-version 5 ios/Keyboard/SwipeEditor.swift ios/Tests/main.swift -o build/ios-editor-tests
./build/ios-editor-tests
```

With the [Android toolchain](../android/README.md) configured, run

```sh
(cd android && gradle --no-daemon :app:testDebugUnitTest :app:assembleDebug)
```

These tests cannot reproduce every callback or host transformation on a phone. Before introducing asynchronous ranking, implement ordered handling of accepted Instant inputs. Discarding an older Pick result is intentional. Silently dropping an accepted Instant word is not acceptable.

## Device baseline

Record the actual version, source commit, model, OS, mode and editor. Internal build 0.1.0 (2) is a baseline from a1edaa19. Use only fictional text. In the practice field try “call my mother” in Instant. Try “mother” in a blank field in Pick and verify the field stays blank until selection. Move the cursor before choosing and observe whether the pending choice disappears.

For comparison with the usual keyboard, use the same plain Notes body on both sides. The practice app disables autocorrection. Keep the small seed exercise separate from daily-use comparisons. Do not submit private messages, real gesture recordings or identifying screenshots.
