# SPDX-License-Identifier: Apache-2.0
"""Offline next-word experiment. Reads pinned corpora, never a host prompt."""
import argparse
import hashlib
import os
from pathlib import Path
import re

for name in ("OMP_NUM_THREADS", "OPENBLAS_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ[name] = "1"
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "build/neural"
INPUTS = {
    "dialogue.txt": "131e1bf639661064da19a4514e23b71893450efde01c3744d0b369945c23e15d",
    "work.txt": "28c5a12a537b0ca328852eee5ef80a43301b9a99137a692325c6916db52e9bcb",
}
DIM = 24
DECAY = np.array([1., .58, .41, .32, .26, .22, .19, .17])
SEED = 261217


def sentences(extra):
    unique = {}
    files = {ROOT / "model" / name: checksum for name,checksum in INPUTS.items()}
    if extra:
        files[extra] = "5d712ab85da05b36d467bbaa6c1320c5aada2042a7233ed6d2356a16b557f76a"
    for name, checksum in files.items():
        data = name.read_bytes().replace(b"\r\n", b"\n")
        if hashlib.sha256(data).hexdigest() != checksum:
            raise ValueError(f"unexpected data in {name}")
        for line in data.decode("ascii").splitlines():
            if not re.fullmatch("[a-z]+( [a-z]+)+", line):
                raise ValueError("bad sentence")
            unique[line] = line.split()
    return list(unique.values())


def samples(rows, ids):
    # Unknown words and left padding share an immutable zero embedding.
    x, y = [], []
    for row in rows:
        data = [ids.get(word, 0) for word in row]
        for i, target in enumerate(data):
            if i and target:
                window = data[max(0, i-len(DECAY)):i][::-1]
                x.append(window + [0] * (len(DECAY)-len(window)))
                y.append(target)
    return np.asarray(x), np.asarray(y)


def states(x, embed):
    return np.tanh((embed[x] * DECAY[None, :, None]).sum(axis=1))


def probabilities(h, output, base):
    z = h @ output.T + base
    z -= z.max(axis=1, keepdims=True)
    exp = np.exp(z)
    return exp / exp.sum(axis=1, keepdims=True)


def train(rows, rounds, dev=None):
    vocab = [""] + sorted({w for row in rows for w in row})
    ids = {word: i for i, word in enumerate(vocab)}
    x, y = samples(rows, ids)
    prior = np.bincount(y, minlength=len(ids)).astype(float)
    # Words seen only in the first position must never become predictions.
    valid = prior > 0
    prior /= prior.sum()
    base = np.log(prior, where=valid, out=np.full_like(prior, -np.inf))
    if dev:
        dx, dy = samples(dev, ids)
        keep = valid[dy]
        dx, dy = dx[keep], dy[keep]
        losses = [-np.mean(base[dy])]
        print("development targets", len(dy), "/", sum(len(row)-1 for row in dev))
    rng = np.random.default_rng(SEED)
    embed, output = rng.normal(0, .09, size=(2, len(ids), DIM))
    embed[0] = 0
    output[~valid] = 0
    m = np.zeros((2, len(ids), DIM))
    v = np.zeros_like(m)
    step = 0
    for epoch in range(rounds):
        ids_epoch = rng.permutation(len(y))
        for offset in range(0, len(y), 128):
            idx = ids_epoch[offset:offset+128]
            xx, yy = x[idx], y[idx]
            h = states(xx, embed)
            dz = probabilities(h, output, base)
            dz[np.arange(len(idx)), yy] -= 1
            dz /= len(idx)
            dh = (dz @ output) * (1 - h*h)
            de = np.zeros_like(embed)
            np.add.at(de, xx, dh[:, None, :] * DECAY[None, :, None])
            de[0] = 0
            grad = np.stack([de, dz.T @ h])
            step += 1
            m = .9*m + .1*grad
            v = .999*v + .001*(grad*grad)
            delta = .015 * (m/(1-.9**step)) / (np.sqrt(v/(1-.999**step)) + 1e-8)
            embed -= delta[0]
            output -= delta[1]
        if dev:
            probs = probabilities(states(dx, embed), output, base)
            losses.append(-np.log(probs[np.arange(len(dy)), dy]).mean())
    if dev:
        best = int(np.argmin(losses))
        print(f"development mean NLL prior={losses[0]:.6f} best={losses[best]:.6f} epoch={best}")
        if best == 0:
            raise ValueError("no improvement on development prefixes")
        return best
    # Outside the network the host already has a frequency and geometry prior.
    # Remove the shared shift so zero corresponds to the prior-weighted mean.
    output[valid] -= prior @ output
    return vocab, embed, output, x, y


def quantize(weights):
    scale = np.max(np.abs(weights))/127.
    return np.rint(weights / scale).astype(np.int8), float(scale)


def export(vocab, embed, output, x, y, *, extra):
    if len(vocab) >= 65536:
        raise ValueError("too many tokens")
    offsets = np.cumsum([0] + [len(w) for w in vocab])
    if offsets[-1] >= 65536:
        raise ValueError("word pool too long")
    ie, se = quantize(embed)
    io, so = quantize(output)
    OUT.mkdir(exist_ok=True, parents=True)
    path = OUT / "neural_data.h"
    with path.open("w", encoding="ascii", newline="\n") as f:
        def write(line):
            print(line, file=f)
        if extra:
            write("// Local experiment trained with normalized CLINC150, Larson et al. (2019).")
            write("// Retain model/CLINC150.md and model/CLINC150-LICENSE.txt (CC BY 3.0).")
        else:
            write("// SPDX-License-Identifier: Apache-2.0")
        write("// Generated by experiments/neural/train.py")
        write("#pragma once\n#include <cstdint>\nnamespace neural::data {")
        write(f"inline constexpr int dim = {DIM};")
        write(f"inline constexpr float inputScale={se.hex()}f, outputScale={so.hex()}f;")
        write("inline constexpr float decay[] = {" + ",".join(f"{v.hex()}f" for v in DECAY) + "};")
        write('inline constexpr char words[] =')
        for i in range(0, len(vocab), 12):
            write('    "' + ''.join(vocab[i:i+12]) + '"')
        write(";\ninline constexpr std::uint16_t offsets[] = {")
        for i in range(0, len(offsets), 12):
            write("    " + ",".join(map(str,offsets[i:i+12])) + ",")
        write("};")
        for name, matrix in (("inputs", ie), ("outputs", io)):
            write(f"inline constexpr std::int8_t {name}[][dim] = {{")
            for row in matrix:
                write("    {" + ",".join(map(str, row)) + "},")
            write("};")
        write("} // namespace neural::data")
    # Cross-language parity vectors from training only.
    rng = np.random.default_rng(SEED+1)
    probe = rng.choice(len(y), size=256, replace=False)
    candidates = y[probe].copy()
    candidates[::2] = rng.permutation(candidates[::2])
    h = states(x[probe], ie*se)
    logits = (h * (io[candidates]*so)).sum(axis=1)
    original = (states(x[probe], embed)*output[candidates]).sum(axis=1)
    with (OUT / "parity.tsv").open("w", encoding="ascii", newline="\n") as f:
        for row, candidate, score in zip(x[probe], candidates, logits):
            prefix = " ".join(vocab[i] for i in row[::-1] if i)
            print(prefix, vocab[candidate], score, sep="\t", file=f)
    size = ie.nbytes+io.nbytes+2*len(offsets)+int(offsets[-1])+1+4*(2+len(DECAY))
    print("vocabulary", len(vocab)-1, "prediction examples", len(y), "table bytes", size)
    print("quantization mean absolute logit change", np.abs(logits-original).mean())
    print("generated header sha256", hashlib.sha256(path.read_bytes()).hexdigest())


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--extra", type=Path, help="Optional pinned CLINC experiment corpus")
    args = parser.parse_args()
    rows = sentences(args.extra)
    # Split by sentence, never mix prefixes from a row across partitions.
    split = np.random.default_rng(SEED).permutation(len(rows))
    dev_rows = set(split[:len(rows)//6])
    epochs = train([r for i,r in enumerate(rows) if i not in dev_rows], 20,
                   [r for i,r in enumerate(rows) if i in dev_rows])
    export(*train(rows, epochs), extra=args.extra)
