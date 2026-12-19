#!/bin/bash
set -euo pipefail
# This test installs a development AU. Never run on a personal/self-hosted Mac.
[[ "${GITHUB_ACTIONS:-}" == true && "${RUNNER_ENVIRONMENT:-}" == github-hosted ]] || exit 1

bundle='package/TG Capture.component'
plist="$bundle/Contents/Info.plist"
dir="$HOME/Library/Audio/Plug-Ins/Components"
installed="$dir/TG Capture.component"
plistbuddy=/usr/libexec/PlistBuddy
type="$("$plistbuddy" -c 'Print :AudioComponents:0:type' "$plist")"
subtype="$("$plistbuddy" -c 'Print :AudioComponents:0:subtype' "$plist")"
manufacturer="$("$plistbuddy" -c 'Print :AudioComponents:0:manufacturer' "$plist")"
echo "Packaged AU identity: $type $subtype $manufacturer"
[[ "$type" == aumu && "$subtype" == TgCj && "$manufacturer" == TwGe ]] || {
  echo "::error::Unexpected AU metadata; inspect generated Info.plist"
  plutil -p "$plist"
  exit 1
}
plutil -lint "$plist"
mkdir -p "$dir"
# Hosted runner only; remove specifically the test component, not other AUs.
rm -rf "$installed"
ditto "$bundle" "$installed"
codesign --verify --strict "$installed"
echo "Installed test AU at $installed"
ls -ld "$installed"
plutil -p "$installed/Contents/Info.plist"

# AUv2 registration is asynchronous. Refresh the per-user registrar and wait
# for the exact packaged identity, rather than assuming a three-second sleep.
killall AudioComponentRegistrar 2>/dev/null || true
registered=false
for attempt in {1..12}; do
  echo "AU discovery attempt $attempt/12"
  auval -a > "$RUNNER_TEMP/tg-au-list.txt" 2>&1 || true
  if awk -v t="$type" -v s="$subtype" -v m="$manufacturer" '$1==t && $2==s && $3==m { found=1 } END { exit !found }' "$RUNNER_TEMP/tg-au-list.txt"; then
    registered=true
    break
  fi
  sleep 2
done
if [[ "$registered" != true ]]; then
  cat "$RUNNER_TEMP/tg-au-list.txt"
  echo "::error::AU registration failed before plugin validation; editor test not run"
  exit 1
fi

# A registered component must pass Apple validation and both real editor cycles.
auval -v "$type" "$subtype" "$manufacturer" | tee "$RUNNER_TEMP/tg-auval.txt"
grep -Fq 'AU VALIDATION SUCCEEDED' "$RUNNER_TEMP/tg-auval.txt" || {
  echo "::error::auval did not report success"
  exit 1
}
mkdir -p screens
xcrun clang++ -std=c++17 -fobjc-arc Tests/OpenAU.mm -framework WebKit -framework Cocoa -framework AudioUnit -framework AudioToolbox -o "$RUNNER_TEMP/openAU"
"$RUNNER_TEMP/openAU" | tee "$RUNNER_TEMP/tg-editor-test.txt"
grep -Fq 'Editor cycle 1 completed' "$RUNNER_TEMP/tg-editor-test.txt"
grep -Fq 'Editor cycle 2 completed' "$RUNNER_TEMP/tg-editor-test.txt"
grep -Fq 'Editor resize smoke 1 completed' "$RUNNER_TEMP/tg-editor-test.txt"
grep -Fq 'Editor resize smoke 2 completed' "$RUNNER_TEMP/tg-editor-test.txt"
echo 'TG Capture: AU validation, resize smoke and two editor cycles passed'
