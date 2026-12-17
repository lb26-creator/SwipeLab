# Offline lexicon prototype

The prototype tests local storage and retrieval. The shipping keyboards and the
seed scorer do not load packs. There is no production vocabulary here.
Keep the [input review](../lexicon/README.md) in force before importing any
new source. Never package the synthetic test output.

## Reproduce from the repository root

```sh
c++ -std=c++17 -Wall -Wextra -Werror -pedantic -Icore -O2 tests/lexicon.cpp -o /tmp/lexcheck
python3 -B tests/lexicon.py /tmp/lexcheck
```

The test builds 100,000 unique synthetic strings of eight letters in both input
orders, compares the bytes, searches all entries and rejects malformed source
and binary data. The resulting temporary pack is 1,302,720 bytes with up to
157 entries per endpoint pair. English has a different distribution. These
figures exclude gesture shapes, context, file mapping overhead and build-time
Python memory. They establish neither device latency nor prediction accuracy.

## Format and use

Run `python3 tools/pack_lexicon.py words.tsv new.slx` on prototype input.
Use one lowercase ASCII spelling of 2–48 letters per line, a tab and a
decimal prior of 0–255. The compiler rejects duplicate words and more than
one million entries. It leaves existing output files untouched. The prior is
an opaque byte until calibrated by a scorer.

SLX1 contains a four-byte magic string, a little-endian uint32 count, 677
uint32 record indices, count + 1 uint32 byte offsets and the data. Each data
record contains the prior and the spelling without a terminator. Records are
grouped by first and last letter in alphabetical order, then sorted by
spelling. Each index table ends with a sentinel.

Open a `swipelab::Lexicon` on immutable bytes that outlive all returned
views. Opening checks the full structure once and clears the view on failure.
Verify source authenticity and a trusted digest separately before any future
deployment. Structural validation cannot detect every altered word or prior.

- `find(word)` uses binary search within a bucket. An empty word means absent.
- `endpoints(first, last)` returns a half-open range for `at(i)` in constant time.
  A gesture decoder must visit **all** plausible start and end keys within
  its tolerance. Using only the closest pair would silently discard candidates.
- Use stable candidate IDs for ties when integrating a decoder. Pack order
  does not encode the seed scorer's tie order. Compare against exhaustive
  search and measure candidate recall on real gestures before enabling it.
