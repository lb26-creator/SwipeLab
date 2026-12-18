#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Use the archive from this run. Never retrieve a signing input from a PR.
set -euo pipefail
set +x
umask 077
: "${RUNNER_TEMP:?Expected a GitHub-hosted runner}"
archive="$RUNNER_TEMP/SwipeLab.xcarchive"
test -d "$archive/Products/Applications/SwipeLab.app/PlugIns/SwipeLabKeyboard.appex"
tmp=$(mktemp -d "$RUNNER_TEMP/swipelab-sign.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
mode="${1:-}"
case "$mode" in
  check)
    # Test the export settings without loading any account credentials.
    APPLE_TEAM_ID='TESTTEAM00'
    ;;
  upload)
    if [[ "${GITHUB_EVENT_NAME:-}" != workflow_dispatch || "${GITHUB_REF:-}" != refs/heads/main ]]; then
      echo "Use a manual run on main for TestFlight." >&2
      exit 1
    fi
    if [[ ! "${REVIEWED_SHA:-}" =~ ^[0-9a-f]{40}$ || "${GITHUB_SHA:-}" != "$REVIEWED_SHA" || "$(git rev-parse HEAD)" != "$REVIEWED_SHA" ]]; then
      echo "Signing requires the reviewed source revision." >&2
      exit 1
    fi
    : "${APPLE_TEAM_ID:?Add APPLE_TEAM_ID to the testflight environment}"
    : "${ASC_KEY_ID:?Add ASC_KEY_ID to the testflight environment}"
    : "${ASC_ISSUER_ID:?Add ASC_ISSUER_ID to the testflight environment}"
    : "${ASC_PRIVATE_KEY:?Add the complete p8 as ASC_PRIVATE_KEY in the testflight environment}"
    if [[ ! "$ASC_KEY_ID" =~ ^[A-Z0-9]{10}$ || ! "$ASC_ISSUER_ID" =~ ^[A-Fa-f0-9]{8}-([A-Fa-f0-9]{4}-){3}[A-Fa-f0-9]{12}$ ]]; then
      echo "Check the team key ID and issuer UUID in App Store Connect." >&2
      exit 1
    fi
    keyfile="$tmp/AuthKey_${ASC_KEY_ID}.p8"
    printf '%s\n' "$ASC_PRIVATE_KEY" > "$keyfile"
    unset ASC_PRIVATE_KEY
    if ! openssl pkey -in "$keyfile" -passin pass: -noout >/dev/null 2>&1; then
      echo "ASC_PRIVATE_KEY must contain the multiline .p8 file, including its header and footer." >&2
      exit 1
    fi
    ;;
  *) echo "Expected check or upload" >&2; exit 2 ;;
esac
if [[ ! "$APPLE_TEAM_ID" =~ ^[A-Z0-9]{10}$ ]]; then
  echo "The Apple developer team ID should be ten letters or digits." >&2
  exit 1
fi
APPLE_TEAM_ID="$APPLE_TEAM_ID" python3 - "$tmp/ExportOptions.plist" <<'PY'
import os, plistlib, sys
settings = {
    'method': 'app-store-connect',
    'destination': 'upload',
    'teamID': os.environ['APPLE_TEAM_ID'],
    'signingStyle': 'automatic',
    'manageAppVersionAndBuildNumber': False,
    'testFlightInternalTestingOnly': True,
    'uploadSymbols': True,
}
with open(sys.argv[1], 'wb') as output:
    plistlib.dump(settings, output)
PY
plutil -lint "$tmp/ExportOptions.plist"
xcodebuild -help > "$tmp/usage" 2>&1
if ! grep -q 'testFlightInternalTestingOnly' "$tmp/usage"; then
  echo "This Xcode version does not advertise internal-only export. Stopping." >&2
  exit 1
fi
if [[ "$mode" == check ]]; then
  echo "Internal-only export configuration checked. No signing request or upload."
  exit 0
fi
xcodebuild -exportArchive \
  -archivePath "$archive" -exportPath "$tmp/Export" \
  -exportOptionsPlist "$tmp/ExportOptions.plist" \
  -allowProvisioningUpdates \
  -authenticationKeyPath "$keyfile" \
  -authenticationKeyID "$ASC_KEY_ID" \
  -authenticationKeyIssuerID "$ASC_ISSUER_ID"
