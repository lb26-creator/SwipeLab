#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Both the signing job and native CI must use the same project generator.
set -euo pipefail
: "${RUNNER_TEMP:?Expected a GitHub-hosted runner}"
: "${GITHUB_PATH:?Expected GitHub Actions path output}"
work=$(mktemp -d "$RUNNER_TEMP/swipelab-generator.XXXXXXXX")
cd "$work"
curl --fail --location --silent --show-error --retry 3 --max-time 120 \
  https://github.com/yonaskolb/XcodeGen/releases/download/2.49.1/xcodegen.zip \
  --output xcodegen.zip
echo '85a9fc411a8d0c1679093b9cd56f6cc4d6b360758eb8a0819cc730e10730f63b  xcodegen.zip' | shasum -a 256 -c -
unzip -q xcodegen.zip -d release
binary=$(find "$work/release" -type f -name xcodegen -print -quit)
test -n "$binary"
chmod +x "$binary"
"$binary" version
dirname "$binary" >> "$GITHUB_PATH"
