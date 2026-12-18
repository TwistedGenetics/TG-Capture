#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
exec > >(tee "Mac-build.log") 2>&1
command -v cmake >/dev/null || { echo "Install CMake 3.22 or newer first."; exit 1; }
xcrun --find clang++ >/dev/null
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="$(uname -m)"
cmake --build build --target TGTests --parallel 4
ctest --test-dir build --output-on-failure
cmake --build build --target TGCapture_Standalone TGCapture_VST3 TGCapture_AU --parallel 4
dir="$PWD/build/TGCapture_artefacts/Release"
for f in "$dir/Standalone/TG Capture.app" "$dir/VST3/TG Capture.vst3" "$dir/AU/TG Capture.component"; do
 test -d "$f"
 codesign --force --sign - "$f"
 codesign --verify --strict "$f"
done
echo "Build complete. No plug-ins installed."
open "$dir"
