# SPDX-License-Identifier: Apache-2.0
"""Exercise the real prototype lock and mutate only temporary copies."""
import json
import tempfile
import unittest
from pathlib import Path

from tools.verify_inputs import ROOT, verify


class PrototypeInputs(unittest.TestCase):
    def setUp(self):
        self.lock = json.loads((ROOT / "lexicon/sources.lock").read_text(encoding="utf-8"))
        self.inputs = self.lock["inputs"]

    def test_windows_line_endings_and_changed_bytes(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            files = list(self.lock["documents"]) + [item["path"] for item in self.inputs]
            for name in files:
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                lf = (ROOT / name).read_bytes().replace(b"\r\n", b"\n")
                path.write_bytes(lf.replace(b"\n", b"\r\n"))
            verify(self.lock, root)
            for name in files:
                with self.subTest(name=name):
                    path = root / name
                    data = path.read_bytes()
                    path.unlink()
                    with self.assertRaisesRegex(ValueError, "missing"):
                        verify(self.lock, root)
                    path.write_bytes(data + b"changed")
                    with self.assertRaisesRegex(ValueError, "input changed"):
                        verify(self.lock, root)
                    path.write_bytes(data)

    def test_missing_input(self):
        self.inputs.pop()
        with self.assertRaisesRegex(ValueError, "missing inputs"):
            verify(self.lock)

    def test_duplicate_input(self):
        self.inputs.append(self.inputs[0])
        with self.assertRaisesRegex(ValueError, "unexpected input"):
            verify(self.lock)

    def test_unknown_input(self):
        self.inputs.append(dict(self.inputs[0], path="lexicon/other.tsv"))
        with self.assertRaisesRegex(ValueError, "unexpected input"):
            verify(self.lock)

    def test_fixture_cannot_become_vocabulary(self):
        fixture = next(item for item in self.inputs if item["use"] == "regression")
        fixture["use"] = "prototype"
        with self.assertRaisesRegex(ValueError, "unexpected input"):
            verify(self.lock)

    def test_release_promotion(self):
        for item in self.inputs:
            with self.subTest(name=item["path"]):
                original = item["release_review"]
                item["release_review"] = "approved"
                with self.assertRaisesRegex(ValueError, "unexpected input"):
                    verify(self.lock)
                item["release_review"] = original
        self.lock["scope"] = "release"
        with self.assertRaisesRegex(ValueError, "prototype input lock"):
            verify(self.lock)

    def test_unlisted_notice(self):
        self.inputs[0]["notice"] = "other"
        with self.assertRaisesRegex(ValueError, "unexpected notice"):
            verify(self.lock)
