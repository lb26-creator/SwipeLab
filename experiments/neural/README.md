# Offline neural ranker experiment

The existing statistical ranker wins this small comparison. This experiment
stays separate from both keyboards and the shared scoring path. No customer
text, typed messages or network requests enter the trainer or predictor.

## Reproduce from the repository root

The reference run used Python 3.12.16, NumPy 2.3.5 and GCC 14.2 on Linux.
The Python script emits a temporary header and parity probes under
`build/neural/`. The binary uses C++17 and the standard library only.

```sh
python3 experiments/neural/train.py
c++ -std=c++17 -Wall -Wextra -Werror -pedantic -O2 -Icore -iquote build/neural \
    experiments/neural/compare.cpp core/rerank.cpp -o build/neural/compare_net
./build/neural/compare_net
```

The training inputs are the two pinned, synthetic files `model/dialogue.txt`
and `model/work.txt`. Duplicate sentences count once. The frozen model uses
a deterministic sentence split to select the epoch with the lowest mean
negative log likelihood among 20 training epochs. On the development split,
624 of 737 next words had support in the training targets. On this subset
the unigram prior scored 5.5551 nats and the model scored 4.7523 at epoch 4.
The trainer then refits from scratch on all 757 sentences for four epochs.
Two independent runs on this toolchain emitted an identical header with
SHA-256 `135920b048bbb51dfd24fe52706468e6875ad8330d5a7191da48e8d937674b85`.
Floating point libraries can affect exact reproduction across systems.

## Scoring

The model pools up to eight 24-dimensional word embeddings with decaying
weights, applies tanh and scores each candidate by a dot product. Training
uses Adam and full softmax with a fixed unigram log prior. Inference drops
that prior so the host can supply its own frequency and geometry evidence.
The output vectors are centered using unigram weights. A positive logit z
reduces cost by 0.42 times tanh(z/2). Unknown candidates get no bonus.
Read-only symmetric int8 matrices, two float scales, decay coefficients,
word spellings and offsets total 60,010 bytes before alignment. Computation
uses float accumulation. The ranker has no editor access and keeps no
per-user state.

The comparison checks C++ and NumPy against 256 quantized training probes
before opening the evaluation file. Maximum absolute logit error was below
0.000001 on the reference run. Mean absolute change from unquantized NumPy
logits was 0.00791. Address and undefined behavior sanitizers passed with
leak detection disabled under ptrace.

## Paired results

The architecture, weights and boost rule were frozen before running
`tests/lm_blind.tsv`. This is a pre-existing synthetic diagnostic. Its
results were already known for the statistical model. Each of the 80
prompts is run twice, giving the two candidates opposing 0.12 cost leads.
Only 36 prompts contain two words in the neural vocabulary of 1,078.
Fixes and losses compare with `kb_rerank` at a5999c5, which also has
handwritten rules and topic cues. These counts measure that specific
system comparison. They do not estimate real-device typing accuracy.

| Ranker | Correct out of 160 | Fixes | New errors |
| --- | ---: | ---: | ---: |
| Statistical baseline | 92 | 0 | 0 |
| Neural | 87 | 12 | 17 |
| Larger of the two bonuses for each candidate | 88 | 8 | 12 |

## Optional CLINC150 comparison

To repeat with the additional 5,027 normalized utterances see the
[attribution and source terms](../../model/CLINC150.md). Keep the notice
and license with any derived artifacts. The generated weights stay local.

```sh
./build/neural/compare_net model/clinc.txt
python3 experiments/neural/train.py --extra model/clinc.txt
c++ -std=c++17 -Wall -Wextra -Werror -pedantic -O2 -Icore -iquote build/neural \
    experiments/neural/compare.cpp core/rerank.cpp -o build/neural/compare_net
./build/neural/compare_net model/clinc.txt
```

The expanded model used the same architecture and stopping procedure.
It trained for three epochs on 36,649 prefix-target examples and produced
100,174 bytes of tables for 1,793 spellings. The optional comparison
argument excludes prompts where the entire prefix plus target occurs in
the extra training text after normalization. It also excludes the reverse
contrast. This removes one pair and leaves the following common set.

| Ranker | Correct out of 156 | Fixes | New errors |
| --- | ---: | ---: | ---: |
| Statistical baseline | 90 | 0 | 0 |
| Neural, original data | 84 | 11 | 17 |
| Neural, expanded data | 83 | 18 | 25 |
| Larger bonus, original data | 85 | 7 | 12 |
| Larger bonus, expanded data | 85 | 16 | 21 |

Vocabulary coverage rose from 34 to 38 complete pairs out of 78 prompts.
The larger training set did not improve first-choice accuracy on this
diagnostic. Retain the existing statistical scorer for now.
