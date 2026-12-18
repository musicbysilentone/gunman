#!/bin/bash
# GUNMAN installer for macOS – double-click in Finder (or run in Terminal).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
LIB_DIR="/Users/Shared/GUNMAN/Library"

echo "Installing GUNMAN.vst3 -> $VST3_DIR"
mkdir -p "$VST3_DIR"
rm -rf "$VST3_DIR/GUNMAN.vst3"
cp -R "$HERE/GUNMAN.vst3" "$VST3_DIR/"
# The build is ad-hoc signed, not notarized: remove the download quarantine so the DAW can load it.
xattr -dr com.apple.quarantine "$VST3_DIR/GUNMAN.vst3" 2>/dev/null || true

echo "Installing library -> $LIB_DIR (your files in User/ are kept)"
mkdir -p "$LIB_DIR/User"
for item in "$HERE/Library/"*; do
  name="$(basename "$item")"
  [ "$name" = "User" ] && continue
  rm -rf "$LIB_DIR/$name"
  cp -R "$item" "$LIB_DIR/"
done
xattr -dr com.apple.quarantine "$LIB_DIR" 2>/dev/null || true

echo ""
echo "Done. Rescan plugins in your DAW and load GUNMAN (Instrument)."
