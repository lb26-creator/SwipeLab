# Expanded US English keyboard experiment

Based on [the offline scorer](offline-lm.md) at a5999c5. This branch changes the shared gesture path used by both keyboards. The standalone shortlist API and the previous learned weights stay in place. Only the host can insert text. There is no automatic rewrite, network inference, persistent learning or new access permission.

## What the larger dictionary buys

The keyboard can consider 126,720 swipeable spellings, including 443 previous entries. The [source pack](../core/english.inc) supplies the rest. This is dictionary coverage. The separate language model still recognizes 1,814 spellings and uses up to eight preceding words.

The candidate search groups words by first and last keys. Each template has eight quantized centers, one per group of four points. The search discounts possible rounding error and uses the distance between centers as a lower bound before constructing full 32-point paths. Only plausible words receive exact geometry and contextual scoring. In a Linux build the index uses about 2 MB for the path records plus the read-only spelling data. The optional kb_prepare function warms the immutable index without receiving keyboard input. Both mobile clients request this in the background. A first swipe can still wait for initialization.

The default trial enables local path alignment and limits how much context can offset a poor fit. Short templates have few turns to anchor alignment, so their discount is capped. One-word context is limited to 0.45. The previous coarse seed priors are multiplied by 0.9. Supplemental words in the original model sources start at zero, those in the standard US list at −0.35, and large-list-only words at −0.65. These are provisional preferences. They are not measured word frequencies.

## Measurements

Linux, optimized C++17. Both rankers received the same prefix and coordinates. The control uses SWIPELAB_SMALL with the previous language model, geometry and vocabulary. Each message has one ideal path and eight correlated variants with offsets, jitter and rounded corners. Exact counts describe these tests only. The 221-message set helped select settings. A separate writer supplied 180 more messages without viewing the data or scores. The second set was run during final regression work, so reserve new prompts for future independent testing.

| Synthetic test | Control first | Expanded first | Expanded top three | Fixes | New errors |
| --- | ---: | ---: | ---: | ---: | ---: |
| Development, 221 ideal | 112 | 214 | 221 | 102 | 0 |
| Development, 1,768 noisy | 870 | 1,630 | 1,745 | 770 | 10 |
| Second set, 180 ideal | 44 | 176 | 180 | 132 | 0 |
| Second set, 1,440 noisy | 332 | 1,299 | 1,421 | 968 | 1 |
| Second set, 360 noisy from existing words | 332 | 336 | 359 | 5 | 1 |
| Second set, 1,080 noisy from new words | 0 | 963 | 1,062 | 963 | 0 |

An additional full sweep used one ideal path per spelling with an empty sentence prefix. It returned 115,536 of 126,720 first (91.2 percent) and 124,871 in the top three (98.5 percent). Uniform spelling weights overrepresent unusual words relative to ordinary messages.

The second set is deliberately broad. New words explain 963 of its 968 fixes. On the development set's 896 noisy paths for existing words, first choices slipped from 870 to 865. On the older stress set of 2,496 noisy gestures for confusable words, first choices fell from 1,940 to 1,924 (52 fixes and 68 new mistakes). The intended word fell outside the top three 113 times, up from 52. Deliberately ambiguous gestures improved from 213 to 215 out of 390. Wider coverage still creates competition for familiar words. Retest on a phone before considering daily use.

One Linux run measured roughly 33 ms to initialize the index and a median of 0.65 ms with 95th percentile 2.18 ms for warm, noisy paths on the second set. These measurements exclude UI work and are not device latency or battery measurements. The index test checks every added spelling and compares 28 ordered results with a full scan. First-choice probes cover the money/mother, other/mother, yep/Terri, does/this, and/abs and rose/else cases. The legacy suites retain their original vocabulary and ordered fixtures.

## Model selection

The [CLINC150 experiment](../model/CLINC150.md) adds 5,027 filtered, normalized task requests to the original synthetic sentences. The importer and corpus are for offline experiments only. The default app skips these inputs and their derived weights. One overlapping pair is excluded from the 80-prompt test. Both orders at cost gap 0.12 give 156 decisions.

| Model | Correct | Fixes vs current | New errors |
| --- | ---: | ---: | ---: |
| Current statistical | 90 | 0 | 0 |
| Statistical with additional training | 94 | 11 | 7 |
| Small neural model | 84 | 11 | 17 |
| Neural with additional training | 83 | 18 | 25 |

Additional training grew the statistical tables from 79,335 to 322,292 bytes. The longer-context subset fell from 42 to 41 out of 76. The larger statistical model also lost 15 first choices on a development run of 1,768 perturbed paths with the earlier alignment settings. Those mixed results leave the original model in place. See the [neural reproduction guide](../experiments/neural/README.md). The task requests do not represent everyday multi-turn conversations.

## Sources and reproduction

The US spellings are a modified selection of Kevin Atkinson's SCOWL lists from [en-wl/wordlist-diff](https://github.com/en-wl/wordlist-diff/tree/71d7dd07676edb60ade43552e10b41314b7e9287), tag rel-2026.02.25. Copyright 2000-2026 by Kevin Atkinson. Preserve the [complete notice and permission](../lexicon/scowl/SCOWL.txt) with all copies. Both mobile build configurations bundle it. The generator checks upstream SHA-256 values, selects lowercase ASCII words of 2–24 letters, excludes zero-motion spellings and seed duplicates, groups the remaining words and adds ranking tiers. Proper names, accents and contractions remain limited. The pack has not received a full review of unwanted suggestions.

Use the repository root and a local directory containing the unmodified en_US.txt, en_US-large.txt and Copyright files from that snapshot. The regular build uses the checked-in header and needs no dictionary download.

~~~sh
python3 tools/build_english.py /path/to/pinned/files --check
make test
make check-reference
make sanitize
make compare-corpus
make sweep
~~~

The C++ helper in [personal_words.h](../core/personal_words.h) supports up to 32 explicit additions in an opted-in ordinary field. A host must reset it at field changes, blur and withdrawal. It is tested through kb_rank_personal and remains outside both mobile UIs. No automatic learning is enabled.

The iOS host adds a [comparison trial](device-trial.md) for the same fictional messages with both keyboards. Measure corrections, completion time, final errors and any changes to earlier words on hardware with Full Access off. Any automatic rewrite blocks release. Keep only aggregate results.
