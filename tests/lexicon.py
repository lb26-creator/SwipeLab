# SPDX-License-Identifier: Apache-2.0
"""Exercise offline pack generation and run the C++ reader test."""
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from pack_lexicon import compile_pack


def synthetic(i):
    n = (i * 7919231) % (26**8)
    word = bytearray(8)
    for j in range(7, -1, -1):
        word[j] = 97 + n % 26
        n //= 26
    return bytes(word) + b"\t%d\n" % ((i * 7919231) % (26**8) % 256)


def main():
    for bad in (b"", b"aa\t1\naa\t2", b"a\t0", b"aa\t256", b"\x80b\t1",
                b"aa\t-1", b"aa 1", b"a" * 49 + b"\t0", b"Ab\t2", b"aa\t1\n\n"):
        try:
            compile_pack(bad.splitlines(keepends=True))
        except ValueError:
            continue
        raise AssertionError("invalid source accepted")
    assert compile_pack([b"ab\t0\r\n"]) == compile_pack([b"ab\t0"])
    data = compile_pack(map(synthetic, range(100000)))
    assert data == compile_pack(map(synthetic, reversed(range(100000))))
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "test.slx"
        path.write_bytes(data)
        subprocess.run([sys.argv[1], str(path)], check=True)


if __name__ == "__main__":
    main()
