# SPDX-License-Identifier: Apache-2.0
"""Verify the two prototype inputs. No network or external dependencies."""
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def verify(lock):
    if lock["version"] != 1 or lock["scope"] != "prototype-only":
        raise ValueError("expected a v1 prototype input lock")
    expected = {"core/seeds.h": "pending", "tests/fixtures/seed-v1.tsv": "test-only"}
    for item in lock["inputs"]:
        name = item["path"]
        if name not in expected or item["release_review"] != expected.pop(name):
            raise ValueError(f"unexpected input or review status: {name}")
        for field in ("origin", "purpose"):
            if not item[field].strip():
                raise ValueError(f"missing {field}: {name}")
        if item["notice"] != "NOTICE" or item["license"] != "LICENSE":
            raise ValueError(f"unexpected notice or license: {name}")
        for field in ("notice", "license"):
            if not (ROOT / item[field]).is_file():
                raise ValueError(f"missing {field}: {name}")
        data = (ROOT / name).read_bytes().replace(b"\r\n", b"\n")
        digest = hashlib.sha256(data).hexdigest()
        if digest != item["sha256"]:
            raise ValueError(f"input changed: {name} ({digest})")
        print(digest, name)
    if expected:
        raise ValueError(f"missing inputs: {sorted(expected)}")


if __name__ == "__main__":
    verify(json.loads((ROOT / "lexicon/sources.lock").read_text(encoding="utf-8")))
