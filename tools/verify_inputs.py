# SPDX-License-Identifier: Apache-2.0
"""Verify prototype inputs and their accompanying documents offline."""
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def check_hash(root, name, expected):
    path = root / name
    if not path.is_file() or path.is_symlink():
        raise ValueError(f"missing or linked input: {name}")
    data = path.read_bytes().replace(b"\r\n", b"\n")
    digest = hashlib.sha256(data).hexdigest()
    if digest != expected:
        raise ValueError(f"input changed: {name} ({digest})")


def verify(lock, root=ROOT):
    if lock["version"] != 2 or lock["scope"] != "prototype-only":
        raise ValueError("expected a v2 prototype input lock")
    if set(lock["documents"]) != {"NOTICE", "LICENSE", "lexicon/scowl/SCOWL.txt",
                                  "model/CLINC150.md", "model/CLINC150-LICENSE.txt"}:
        raise ValueError("expected exactly NOTICE and LICENSE")
    for name, digest in lock["documents"].items():
        check_hash(root, name, digest)
    expected = {
        "core/seeds.h": ("prototype", "pending"),
        "tests/fixtures/seed-v1.tsv": ("regression", "test-only"),
        "core/semantic.h": ("prototype", "pending"),
        "core/grammar.h": ("prototype", "pending"),
        "tests/fixtures/context-v2.tsv": ("regression", "test-only"),
        "model/dialogue.txt": ("prototype", "pending"),
        "model/work.txt": ("prototype", "pending"),
        "model/work_topics.txt": ("prototype", "pending"),
        "model/everyday_topics.txt": ("prototype", "pending"),
        "core/lm_weights.h": ("prototype", "pending"),
        "tests/lm_holdout.tsv": ("regression", "test-only"),
        "tests/lm_blind.tsv": ("regression", "test-only"),
        "tests/lm_gestures.cpp": ("regression", "test-only"),
        "tests/coverage.cpp": ("regression", "test-only"),
        "tests/coverage_fresh.txt": ("regression", "test-only"),
        "core/english.inc": ("prototype", "pending"),
        "model/clinc.txt": ("experiment", "pending"),
    }
    for item in lock["inputs"]:
        name = item["path"]
        if name not in expected or (item["use"], item["release_review"]) != expected.pop(name):
            raise ValueError(f"unexpected input, use or review status: {name}")
        for field in ("origin", "purpose"):
            if not item[field].strip():
                raise ValueError(f"missing {field}: {name}")
        notices = {
            "core/english.inc": ("lexicon/scowl/SCOWL.txt", "lexicon/scowl/SCOWL.txt"),
            "model/clinc.txt": ("model/CLINC150.md", "model/CLINC150-LICENSE.txt"),
        }
        if (item["notice"], item["license"]) != notices.get(name, ("NOTICE","LICENSE")):
            raise ValueError(f"unexpected notice or license: {name}")
        check_hash(root, name, item["sha256"])
    if expected:
        raise ValueError(f"missing inputs: {sorted(expected)}")


if __name__ == "__main__":
    lock = json.loads((ROOT / "lexicon/sources.lock").read_text(encoding="utf-8"))
    verify(lock)
    for item in lock["inputs"]:
        print(item["sha256"], item["path"], item["use"])
    print("LICENSE and NOTICE verified. No release inputs approved.")
