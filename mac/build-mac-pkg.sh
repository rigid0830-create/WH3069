#!/bin/bash
# WH3069 V1.1 macOS installer .pkg (run ON a Mac / GitHub Actions macos runner,
# after mac/build-mac.sh produced WH3069-v1.1-mac/ with .vst3 + .component)
# Installs system-wide: /Library/Audio/Plug-Ins/VST3 + Components (admin prompt).
set -euo pipefail
cd "$(dirname "$0")/.."          # projects/33609-plugin
SRC=WH3069-v1.1-mac
[ -d "$SRC/WH3069.vst3" ] || { echo "Run mac/build-mac.sh first"; exit 1; }
ROOT=$(mktemp -d)
mkdir -p "$ROOT/Library/Audio/Plug-Ins/VST3" "$ROOT/Library/Audio/Plug-Ins/Components"
cp -R "$SRC/WH3069.vst3" "$ROOT/Library/Audio/Plug-Ins/VST3/"
cp -R "$SRC/WH3069.component" "$ROOT/Library/Audio/Plug-Ins/Components/"
# Unsigned pkg (no Apple Developer ID): Gatekeeper will warn on download.
# Users: right-click > Open, or: xattr -dr com.apple.quarantine WH3069-v1.1.pkg
pkgbuild --root "$ROOT" \
  --identifier audio.whitehouse.WH3069 \
  --version 1.0 \
  --install-location / \
  WH3069-v1.1.pkg
rm -rf "$ROOT"
echo "Done: WH3069-v1.1.pkg (unsigned; see README for Gatekeeper note)"
