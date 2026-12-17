#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Build the same unsigned archive in regular CI and for manual TestFlight export.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${RUNNER_TEMP:?supply an absolute temporary directory}"
: "${BUILD_NUMBER:?supply a numeric build number}"
[[ "$BUILD_NUMBER" =~ ^[1-9][0-9]*$ ]] || exit 2
archive="$RUNNER_TEMP/SwipeLab.xcarchive"
xcodegen generate
xcodebuild -project SwipeLab.xcodeproj -scheme SwipeLab -configuration Release \
  -destination 'generic/platform=iOS' -archivePath "$archive" \
  CURRENT_PROJECT_VERSION="$BUILD_NUMBER" \
  CODE_SIGNING_REQUIRED=NO CODE_SIGNING_ALLOWED=NO archive
app="$archive/Products/Applications/SwipeLab.app"
ext="$app/PlugIns/SwipeLabKeyboard.appex"
test -x "$app/SwipeLab"
test -x "$ext/SwipeLabKeyboard"
test -s "$app/Assets.car"
cmp ../lexicon/scowl/SCOWL.txt "$app/SCOWL.txt"
cmp ../lexicon/scowl/SCOWL.txt "$ext/SCOWL.txt"
python3 - "$app" "$ext" "$BUILD_NUMBER" <<'PY'
import pathlib, plistlib, sys
def read_info(path):
    return plistlib.loads((pathlib.Path(path) / 'Info.plist').read_bytes())
app, keyboard = map(read_info, sys.argv[1:3])
assert app['CFBundleIdentifier'] == 'io.github.lb26-creator.swipelab'
assert keyboard['CFBundleIdentifier'] == app['CFBundleIdentifier'] + '.keyboard'
assert app['CFBundleVersion'] == keyboard['CFBundleVersion'] == sys.argv[3]
assert app['CFBundleShortVersionString'] == keyboard['CFBundleShortVersionString']
assert app['CFBundleIcons']['CFBundlePrimaryIcon']['CFBundleIconName'] == 'AppIcon'
assert app['ITSAppUsesNonExemptEncryption'] is False
assert len(app['UISupportedInterfaceOrientations~ipad']) == 4
assert keyboard['NSExtension']['NSExtensionPointIdentifier'] == 'com.apple.keyboard-service'
assert keyboard['NSExtension']['NSExtensionAttributes']['RequestsOpenAccess'] is False
for info in (app, keyboard):
    print("Verified", info['CFBundleIdentifier'], info['CFBundleShortVersionString'], "build", info['CFBundleVersion'])
PY
