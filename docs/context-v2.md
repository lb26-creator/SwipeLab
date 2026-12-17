# Context and swipe experiments

Based on Sprint 1 at 82eb8afac2b59742c645c03da1cb40544696263c. This branch
changes the default C++ scorer for both the shortlist API and gestures.
No keyboard UI, editor, signing, permission or network changes. No mobile
build or comparative user study is implied.

## What changes on this branch

- Index possible start and end letters in 64-entry blocks. Intersect masks
  in original order so equal scores still favor the original candidate.
- Use up to three preceding English words. Cap sentence-start hints at 0.08.
  If a verb or quantitative subject supplies a semantic cue, reduce isolated
  one-word phrase evidence to a quarter of its old weight. Take the strongest
  of phrase, grammar and semantic hints. Recognizing the same verb and object
  across different determiners raises the semantic hint to 0.75, below a
  matching two-word phrase. Only existing candidates are eligible.
- The new rules are handwritten. They cannot distinguish every sense of
  a word or read an entire sentence. For example, after “call my” the next
  word could be “other” in “call my other number”. Close gestures can still
  lose. Neither ranker receives an editor or changes prior words. No text or
  gestures are saved by scoring. Null still disables context in kb_rerank.
  The legacy gesture API treats null as a sentence start.

## Reproduce

Run make test, make check-reference and make sanitize on a C++17 host
with Python 3. The reference test deliberately corrupts one tie and checks
for a failure. SWIPELAB_SEED_ONLY preserves the original scoring control.
Compare build/model/baseline.txt and build/model/contrast.txt for individual
decisions. These prompts are now public development fixtures. Exclude them
from future independent evaluation.

| Linux synthetic test | Sprint 1 | New scorer |
| --- | ---: | ---: |
| Ideal paths ranked first | 438/443 | 438/443 |
| Intended word in three suggestions | 443/443 | 443/443 |
| Two-candidate context decisions | 25/48 | 30/48 |

The 24 authored contexts each run twice with the target ahead or behind by
0.12. Five cases improved and none regressed relative to Sprint 1. Eighteen
are still wrong. Some test words are available only through a host shortlist.
This is a small diagnostic, with no claim of statistical independence.
The original 460 ordered cases stay frozen. Thirteen ideal paths changed
only lower choices in the new fixture. Further tests cover ambiguous
money/mother, cost/price, blocked candidates and a constructed does/this
edge. The 70% M-to-O offset still picks other ahead of mother.

## Kept outside the default keyboard

- SWIPELAB_ALIGNMENT enables tangent adjustment. In the separate geometry
  test with no language evidence it fixed 169 first choices and lost 40
  over 17,720 perturbed synthetic paths. Test actual thumb paths before use.
- [Pack compiler and reader](lexicon-prototype.md) passed the 100,000-entry
  synthetic test. The prototype still has 444 seed entries. A production
  vocabulary and its redistribution review are outstanding.
- SessionPreferences is an optional Pick-mode helper. A host must opt in,
  classify an ordinary field, supply stable IDs, record only current explicit
  taps, and reset on blur or withdrawal. No client uses it yet. No persistent
  dictionary or implicit learning is enabled.

## Device gate

Use fresh fictional prompts in randomized order with both modes, keeping
Full Access off. For paired scorer tests freeze identical shortlists and
count fixes, new mistakes, missing targets and blocked words separately.
Compare end-to-end with the native keyboard using corrections per 100 words,
time, final accuracy and latency. Keep only aggregate counts. Exercise field
changes, moving the cursor, cancellation, repeated taps and stale results.
Any automatic change to an earlier word blocks release.
