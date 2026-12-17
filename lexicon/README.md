# Prototype input register

The [lock](sources.lock) records the inputs admitted to the prototype checks. The repository's [NOTICE](../NOTICE) describes the origin of the seed material. Preserve it and [LICENSE](../LICENSE) with the source. The release reviewer is unassigned. No entry has approval for a production vocabulary, distribution in a release pack or transfer to another party.

| Input | Source and version | Current use | Open review |
|---|---|---|---|
| English spellings and three prior groups | `core/seeds.h` at `a1edaa19` | Prototype recognition and tests | Verify authorship, coverage and notices |
| Phrase evidence | Handwritten examples in the same file | Prototype context scoring | Verify origin separately from spelling data |
| Ordered output fixture | `tests/fixtures/seed-v1.tsv` generated from the same baseline, [reproduction notes](../tests/fixtures/README.md) | Regression tests only | Exclude from training, runtime and independent evaluation |

The context experiment also locks the handwritten rules in `core/grammar.h` and `core/semantic.h` for prototype use and `tests/fixtures/context-v2.tsv` for regression only. No release approval applies.

## Expanded English prototype

The [expanded dictionary](../docs/expanded-english.md) uses a pinned, modified SCOWL US word pack with [source notice](scowl/SCOWL.txt). The [CLINC150 subset](../model/CLINC150.md) is locked for separate offline experiments only. Coverage prompts are evaluation-only. The reviewer for this prototype pass was Codex. No distribution approval is implied.

## Other proposed inputs outside the lock

| Candidate | Disposition |
|---|---|
| ESDB US English, sizes 60 and 70 | No snapshot selected. Review source components, variants and per-component notices before import. |
| Additional conversational forms, names and contractions | No supplement admitted. Record provenance and scope separately for each contribution. |
| Google Books Ngram, SymSpell frequency lists, wordfreq | Alternatives for investigation. No files admitted. Review underlying corpora and derived weights separately. |
| External phrase data, model weights and evaluation sets | None admitted. Keep prompted evaluation separate from tuning and training. |
| Build and runtime dependencies | Review the resolved dependency graph and bundled artifacts separately. Start with Android Gradle plugin 8.11.1, Kotlin 2.2.21, NDK 28.2.13676358, JUnit 4.13.2 (test only), XcodeGen and the platform runtimes. The lock does not cover these. |

Before adding a source, record its version, origin, hash, reviewer, intended uses, attribution, redistribution and transfer conditions. Keep unresolved items out of the pack. No additional language data is downloaded by the verifier.

## Reproduce

Run `make check-inputs` from the repository root with Python 3. It verifies SHA-256 hashes after normalizing CRLF to LF, checks the registered paths and uses, and exercises rejection cases in temporary files. A change to an input, NOTICE or LICENSE requires review before updating the lock. The check validates the declared inputs. It cannot detect arbitrary new includes or data embedded in code. A future pack builder must consume only reviewed sources and enforce a separate release policy.

## Language model inputs

The [offline experiment](../docs/offline-lm.md) locks four synthetic source files under model/ and the derived header core/lm_weights.h for prototype use. The three additional test inputs remain regression-only. The trainer reads only the four named source files. Run make check-inputs to verify the lock and reproduce the weights.
