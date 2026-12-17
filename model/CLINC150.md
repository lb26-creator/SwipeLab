# CLINC150 attribution and offline import

The SwipeLab CLINC150 subset adapts **An Evaluation Dataset for Intent Classification and Out-of-Scope Prediction** by Stefan Larson, Anish Mahendran, Joseph J. Peper, Christopher Clarke, Andrew Lee, Parker Hill, Jonathan K. Kummerfeld, Kevin Leach, Michael A. Laurenzano, Lingjia Tang and Jason Mars, EMNLP-IJCNLP 2019. See the [paper](https://aclanthology.org/D19-1131/), [Clinc source repository](https://github.com/clinc/oos-eval/tree/828f8093932c8fe6ca7936c3d2e52903b1c523de) and [original license](https://github.com/clinc/oos-eval/blob/828f8093932c8fe6ca7936c3d2e52903b1c523de/LICENSE).

The source and SwipeLab's normalized CLINC150 text subset use [Creative Commons Attribution 3.0 Unported](https://creativecommons.org/licenses/by/3.0/). The [license and disclaimer](CLINC150-LICENSE.txt) accompany this notice. The authors and Clinc have not endorsed SwipeLab. Any experimental statistical weights prepared from this subset use its normalized word counts and associations. Preserve this attribution, license and description of changes with the subset and any such distributed models. The import script is separate Apache-2.0 code.

## Reproduction

Download the [original JSON](https://raw.githubusercontent.com/clinc/oos-eval/828f8093932c8fe6ca7936c3d2e52903b1c523de/data/data_full.json) without changing its bytes. From this directory, run the following command with Python 3 and an unused output path.

```sh
python3 import_clinc.py /path/to/data_full.json /path/to/lm_extra.txt
```

| File | SHA-256 |
|---|---|
| Upstream data/data_full.json | 36923c3705a59e08fe9c3883d8bc2dd966ef93e22cb78ac41171782a698d56e0 |
| Upstream LICENSE | e6bc9e9c474700b708f568bac9e5a8a9bcb2b1dad53442f5ba449fcb848b8e76 |
| Normalized text | 5d712ab85da05b36d467bbaa6c1320c5aada2042a7233ed6d2356a16b557f76a |

The script checks both input and output digests. It selects 78 routine topics from the 15,000 in-scope training requests. Validation, test, out-of-scope examples and intent labels are omitted from the output. It lowercases ASCII, removes terminal punctuation, expands listed contractions, splits commas, collapses whitespace and excludes rows with numerals, other punctuation, rejected terms, unsupported lengths or words found in fewer than three distinct normalized requests. It sorts unique requests and writes plain ASCII, one space between words and one LF after each request. The result contains 5,027 requests, 37,220 tokens and 1,169 spellings.

## Limits

Crowd workers responded to scenarios or paraphrased prompts. This is English task-oriented single-turn speech, a narrow sample of how people write messages. Repeated phrasing can skew a small model toward virtual-assistant requests. Topic selection and vocabulary review reduced exposure to identifiers. These filters cannot guarantee anonymization of another dataset. This import runs offline on pinned source data only. Production distribution and device packaging remain separate review decisions.
