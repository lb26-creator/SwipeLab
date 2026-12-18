# SPDX-License-Identifier: Apache-2.0
"""Compare against the frozen expanded engine. Use a checkout with its Git history.
Run at the repository root on Linux. No input downloads or device data.
"""
import os
from pathlib import Path
import subprocess
import tempfile

BASE = "26d6a41b408d578a4ae7fc28b6c07fc86e782094"
def run(*args):
    subprocess.run(args, check=True)

def git(*args):
    return subprocess.check_output(["git", *args])

with tempfile.TemporaryDirectory() as folder:
    work = Path(folder)
    reference = work / "ref"
    reference.mkdir()
    # Compile the original source with its own headers in a separate namespace.
    paths = git("ls-tree", "-r", "--name-only", BASE, "core").decode().splitlines()
    for name in paths:
        target = reference / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(git("show", BASE + ":" + name))
    cc = [os.getenv("CXX", "g++"), "-std=c++17", "-O2"]
    run(*cc, "-Dswipelab=original_model", "-Dkb_prepare=original_prepare",
        "-Dkb_rank=original_rank", "-Dkb_rank_filtered=original_filtered",
        "-Dkb_rank_personal=original_personal", "-c", reference / "core/swipe.cpp",
        "-o", work / "base.o")
    objects = [work / "base.o"]
    for source in ("swipe", "rerank"):
        out = work / (source + ".o")
        run(*cc, "-DSWIPELAB_DIAGNOSTICS", "-c", "core/" + source + ".cpp", "-o", out)
        objects.append(out)
    for suite in ("lm_gestures", "coverage"):
        run(*cc, "-Icore", "-DSWIPELAB_DIAGNOSTICS", "-Dbaseline_filtered=original_filtered",
            "tests/" + suite + ".cpp", *objects, "-o", work / suite)
        run(work / suite)
    run(work / "coverage", "tests/coverage_fresh.txt")
