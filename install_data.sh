#!/usr/bin/env bash
# Push the slimmed Insurgency tutorial data to the APK's private external dir.
set -euo pipefail

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRCENG_OUT="${SRCENG_OUT:-$PROJECT_DIR/dist/srceng}"
PKG="com.insurgency.tutorial"
REMOTE="/sdcard/Android/data/$PKG/files"

if [ ! -f "$SRCENG_OUT/insurgency/gameinfo.txt" ]; then
    echo "ERROR: $SRCENG_OUT/insurgency/gameinfo.txt missing." >&2
    echo "Run: python3 pack_assets.py --slim --out \"$SRCENG_OUT\"" >&2
    exit 1
fi

adb shell mkdir -p "$REMOTE"
echo "Pushing insurgency/ ..."
adb push "$SRCENG_OUT/insurgency" "$REMOTE/"
echo "Pushing platform/ ..."
adb push "$SRCENG_OUT/platform" "$REMOTE/"
if [ -f "$SRCENG_OUT/dxsupport.cfg" ]; then
    adb push "$SRCENG_OUT/dxsupport.cfg" "$REMOTE/"
fi

echo "Data deployed. Launch:"
echo "adb shell am start -n $PKG/.InsTutorialLauncher"
