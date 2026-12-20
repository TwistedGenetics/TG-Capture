#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
exec > >(tee "Mac-build.log") 2>&1
command -v cmake >/dev/null || { echo "Install CMake 3.22 or newer first."; exit 1; }
xcrun --find clang++ >/dev/null
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="$(uname -m)"
cmake --build build --target TGTests RackTests SampleArchiveTests ProjectStateTests EditingTests TraceTests J08Tests LegacyTests AutoTests --parallel 4
ctest --test-dir build --output-on-failure
if command -v node >/dev/null; then
 for suite in WaveformResize ScreenRecall SliceUI J07 J08; do node "Tests/$suite.js"; done
fi
cmake --build build --target TGCapture_AU --parallel 4
dir="$PWD/build/TGCapture_artefacts/Release"
for f in "$dir/AU/TG Capture.component"; do
 test -d "$f"
 codesign --force --sign - "$f"
 codesign --verify --strict "$f"
done
mkdir -p "$dir/package"
ditto "$dir/AU/TG Capture.component" "$dir/package/TG Capture.component"
cp J08.md "$dir/package/"
ditto -c -k --keepParent "$dir/package" "$dir/TG-Capture-J08a-AU-$(uname -m).zip"
echo "Build complete. No plug-ins installed."
open "$dir"
