# Offline language model experiment

This branch builds on [context V2](context-v2.md) at c8d8938. Both C interfaces use the model by default. Define SWIPELAB_V2 to run the prior scorer or SWIPELAB_SEED_ONLY for the earlier seed control. These are separate builds. No change to the mobile editors, permissions, automatic editing policy or signing configuration.

## A concrete decision

With car at cost 0 and project at 0.12, the standalone ranker chose car after “The mechanic fixed it so we can finally start the” and project after “The client signed so we can finally start the”. Both prompts end in the same six words. In another pair the model leaned toward lights after both a dark room and a freezing room. It can overrule a correct weak preference for heat.

## How it works

Two original synthetic text files supply 757 distinct short messages after deduplication, 5,213 running words. The trainer reads only those files and two separately authored lists of 205 topical groups. No private messages, evaluation cases, downloaded weights, telemetry or network service enter training. These are experimental inputs pending review.

The trainer counts next words after one or two preceding words and after individual cues two to eight positions back. It smooths each conditional distribution toward unigram frequencies with four prior observations. For a positive association it encodes (p − p0) / (p + p0) times c / (c + 2), rounded down to an 8-bit score. Here p is the smoothed conditional probability, p0 is the unigram probability and c is the observed pair count. Distant singletons are discarded. Each sorted entry packs the context type, three 12-bit IDs and score in a 64-bit integer. Topic memberships use separate inverted lists.

At inference a bounded window takes up to eight complete ASCII words from the final 256 bytes. Punctuation and unsupported tokens interrupt the new window. The earlier V2 rules still have their own scanner. Read-only binary searches find the applicable rows. The strongest local hint and strongest distant or topical hint can reinforce each other slightly. The learned contribution is capped at 0.68 cost units and competes by maximum with V2 evidence. Scores are ranking hints, not calibrated probabilities. Null disables context in kb_rerank. The legacy gesture API treats null as a sentence start.

The embedded tables occupy 79,335 bytes before alignment or code, with 7,482 learned weights and 1,814 distinct spellings across all sources. They do not expand the gesture dictionary. Only 443 words currently support swipe paths. The model only reorders eligible candidates. It cannot add a missing word, reach an editor or learn from typed text.

## Evidence

These Linux results use synthetic input. Repeated perturbations and two cost orders per prompt are correlated. Never interpret the counts as accuracy on a phone or a comparison with another keyboard.

| Gesture trials after excluding one overlapping pair | V2 correct | New correct | Fixes | New errors |
| --- | ---: | ---: | ---: | ---: |
| Clean, 78 | 73 | 74 | 1 | 0 |
| Noisy, 2,496 | 1,879 | 1,940 | 68 | 7 |
| Deliberately ambiguous, 390 | 193 | 213 | 22 | 2 |

The 39 retained pairs cover 76 distinct swipeable words. The intended word was absent from the top three on 52 noisy trials in each version. A warm Linux run on noisy paths gave median / 95th percentile times around 3.7 / 6.2 microseconds for V2 and 5.1 / 9.1 for this branch. Timing varies. Measure the complete keyboard on device before drawing performance conclusions.

| Two-candidate diagnostics at cost gap 0.12 | V2 correct | New correct | Fixes | New errors |
| --- | ---: | ---: | ---: | ---: |
| Development, excluding overlapping pairs, 264 | 133 | 168 | 41 | 6 |
| Fresh evaluation, 160 | 80 | 92 | 23 | 11 |
| Fresh subset with identical final three words, 76 | 38 | 42 | 11 | 7 |

The first set informed the choice to add topic cues. The second set was written independently after the weights were frozen. Each prompt ran with the intended word initially ahead and behind. Both directions of a contrast were excluded if either full prefix plus target appeared in either sentence corpus or the seed examples. Three development pairs and zero fresh pairs were excluded. This does not remove shorter shared phrases. All prompts are now public regression material.

The fresh set contains 80 prompts, with 62 target occurrences in the model and 21 in the swipe dictionary. Only 24 decisions had both candidates in the swipe dictionary. On those, the score moved from 12 to 14. Fresh results for all candidates at gaps 0.04 and 0.25 were 91 and 86 out of 160 respectively, versus 80 for V2. Collect new prompts for future evaluations.

## Reproduction

Run from the repository root using Python 3 and C++17.

```sh
python3 tools/train_lm.py --check
make test
make check-reference
make sanitize
```

The generator can rebuild the header with python3 tools/train_lm.py. Review sources and refresh the input lock before accepting any changes. The normal build consumes the checked-in header. Make check-lm runs the paired benchmarks, window tests, packed score round trips, and public API stress tests including 2,048 randomized lists on four threads. The original and V2 ordered fixtures remain unchanged. ASan and UBSan ran with leak detection disabled under ptrace. No mobile build or device testing was performed.

For a device trial use fresh fictional prompts, Full Access off, and keep only aggregate results. Count first choices, missing targets, repairs per 100 words, new errors and latency. Test field switches, cursor moves and stale suggestions. Any autonomous change to prior text blocks release.
