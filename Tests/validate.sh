#!/bin/bash
set -eu
[[ "${GITHUB_ACTIONS:-}" == true && "${RUNNER_ENVIRONMENT:-}" == github-hosted ]] || exit 1

dir="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$dir"
ditto 'package/TG Capture.component' "$dir/TG Capture.component"
sleep 3
auval -v aumu TgCj TwGe
xcrun clang++ -std=c++17 -fobjc-arc Tests/OpenAU.mm -framework Cocoa -framework AudioUnit -framework AudioToolbox -o "$RUNNER_TEMP/openAU"
"$RUNNER_TEMP/openAU"
