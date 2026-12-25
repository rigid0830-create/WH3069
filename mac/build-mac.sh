#!/bin/bash
# WH3069 V1.1 macOS build (run ON a Mac, or in GitHub Actions macos runner)
# Produces universal (arm64+x86_64) WH3069.vst3 + WH3069.component (AU), ad-hoc signed.
set -euo pipefail
cd "$(dirname "$0")/.."          # projects/33609-plugin
SRC=WH3069
BUILD=$SRC/build-mac
cmake -S "$SRC" -B "$BUILD" -G Xcode \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build "$BUILD" --config Release
ART="$BUILD/WH3069_artefacts/Release"
OUT=WH3069-v1.1-mac
rm -rf "$OUT"; mkdir -p "$OUT"
cp -R "$ART/VST3/WH3069.vst3" "$OUT/"
cp -R "$ART/AU/WH3069.component" "$OUT/"
# Ad-hoc sign (no Apple Developer ID): lets it load locally after quarantine removal.
codesign --force --deep --sign - "$OUT/WH3069.vst3" "$OUT/WH3069.component"
lipo -info "$OUT/WH3069.vst3/Contents/MacOS/WH3069"
ditto -c -k --keepParent "$OUT" WH3069-v1.1-mac.zip
echo "Done: WH3069-v1.1-mac.zip"
echo "Install: VST3 -> ~/Library/Audio/Plug-Ins/VST3/ ; AU -> ~/Library/Audio/Plug-Ins/Components/"
echo "If macOS blocks it: xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/WH3069.vst3 ~/Library/Audio/Plug-Ins/Components/WH3069.component"
