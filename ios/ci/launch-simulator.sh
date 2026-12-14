#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
# Exercise the actual host on a disposable simulator on this hosted runner.
set -euo pipefail
# simctl boot returns before first-boot migration finishes. Save the selected
# device so the launch step waits for the same simulator after compilation.
id_file="$RUNNER_TEMP/swipelab-simulator-id"
if [[ -s "$id_file" ]]; then
  id=$(cat "$id_file")
else
  id=$(xcrun simctl list devices available -j | python3 -c '
import json, sys
devices = json.load(sys.stdin)["devices"]
print(next((d["udid"] for runtime, group in sorted(devices.items(), reverse=True)
            if ".iOS-" in runtime for d in group
            if d["name"].startswith("iPhone") and d["state"]=="Shutdown"), ""))')
  if [[ -z "$id" ]]; then
    echo "::error::No available iPhone simulator for the launch check."
    exit 1
  fi
fi
if [[ "${1:-}" == --boot ]]; then
  printf '%s\n' "$id" > "$id_file"
  xcrun simctl boot "$id"
  exit 0
fi
app="$RUNNER_TEMP/sim/Build/Products/Debug-iphonesimulator/SwipeLab.app"
test -x "$app/PlugIns/SwipeLabKeyboard.appex/SwipeLabKeyboard"
trap 'xcrun simctl shutdown "$id" >/dev/null 2>&1 || true' EXIT
xcrun simctl bootstatus "$id" -b
xcrun simctl install "$id" "$app"
bundle=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$app/Info.plist")
launch=$(xcrun simctl launch "$id" "$bundle")
echo "$launch"
pid=${launch##* }
[[ "$pid" =~ ^[0-9]+$ ]]
sleep 4
kill -0 "$pid"
echo "Host launched and remained running with the keyboard embedded."
