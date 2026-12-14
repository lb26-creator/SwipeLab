# Seed ranking reference

`seed-v1.tsv` records the full ordered candidate list from `kb_rank_filtered`
using the original core at commit `a1edaa19e73ec36c98e50aaa5f96544d65fe6da0`.
The initial file was produced with Zig 0.14.1 in C++17 mode at `-O2`.
Its SHA-256 with LF line endings is
`bdb39dbba9d6eacb5df2fff056d6d0a1ce3d0e47935a3f76af9ed16e5ac51a13`.

The 460 cases include 443 ideal key-center paths and 17 targeted probes
covering paired contexts, a sentence boundary, candidate blocks, equal
scores and rejected paths. A comma separates candidates in rank order.
A dash denotes no candidates. The inputs are defined in `tests/engine.cpp`.
These cases check reproducibility on the handwritten seed vocabulary.
Generalization to people, other phrases and larger dictionaries needs
separate tests.

From the project root, run `make test` to compare with the checked-in file.
Run `make check-reference` to compare two independent exports and confirm
that swapping the top two tied candidates fails verification. Run
`make sanitize` to exercise the suites under AddressSanitizer and UBSan.

For a proposed ranking change, export to a scratch file first.

```sh
make build/engine_tests
./build/engine_tests --write-reference build/proposed.tsv
diff -u tests/fixtures/seed-v1.tsv build/proposed.tsv
```

Review each changed candidate and its counterexamples before accepting a
change. Use `make regenerate-reference` only for an intentional refresh,
then update this provenance record and the hash in `lexicon/sources.lock`.
Version a different lexicon separately
so the seed results remain comparable.
