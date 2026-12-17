# SPDX-License-Identifier: Apache-2.0
"""Compile an offline prototype lexicon. Never use this format for release."""
import argparse
from pathlib import Path
import re
from struct import pack

LIMIT = 1_000_000


def compile_pack(lines):
    buckets = [{} for _ in range(26 * 26)]
    count = 0
    for number, line in enumerate(lines, 1):
        match = re.fullmatch(rb"([a-z]{2,48})\t([0-9]{1,3})(?:\r?\n)?", line)
        if not match or int(match[2]) > 255:
            raise ValueError(f"invalid record at line {number}")
        word = match[1]
        bucket = buckets[(word[0] - 97) * 26 + word[-1] - 97]
        if word in bucket:
            raise ValueError(f"duplicate at line {number}")
        bucket[word] = int(match[2])
        count += 1
        if count > LIMIT:
            raise ValueError("too many records")
    if not count:
        raise ValueError("empty input")

    starts = bytearray()
    offsets = bytearray()
    data = bytearray()
    for bucket in buckets:
        starts.extend(pack("<I", len(offsets) // 4))
        for word in sorted(bucket):
            offsets.extend(pack("<I", len(data)))
            data.append(bucket[word])
            data.extend(word)
    starts.extend(pack("<I", count))
    offsets.extend(pack("<I", len(data)))
    return b"SLX1" + pack("<I", count) + starts + offsets + data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        with args.source.open("rb") as source:
            data = compile_pack(iter(lambda: source.readline(56), b""))
        with args.output.open("xb") as target:
            target.write(data)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
