#!/usr/bin/env bash
# Fetch the upstream srceng-android Java/SDL layer (GPLv3) required by
# nillerusr/source-engine's liblauncher.so, and align its R package with ours.
set -euo pipefail

APK_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_DIR="${LAUNCHER_SRC:-$APK_DIR/.launcher_src}"
UPSTREAM_URL="${LAUNCHER_URL:-https://github.com/nillerusr/srceng-android.git}"
JAVA_OUT="$APK_DIR/app/src/main/java"
RES_OUT="$APK_DIR/app/src/main/res"
ASSETS_OUT="$APK_DIR/app/src/main/assets"

if [ ! -d "$SRC_DIR/.git" ]; then
    echo "Fetching upstream launcher sources: $UPSTREAM_URL"
    git clone --depth 1 -b android-fixes "$UPSTREAM_URL" "$SRC_DIR"
fi

mkdir -p "$JAVA_OUT/org/libsdl/app" "$JAVA_OUT/com/valvesoftware" "$JAVA_OUT/me/nillerusr" "$RES_OUT" "$ASSETS_OUT"

cp -f "$SRC_DIR"/src/org/libsdl/app/*.java "$JAVA_OUT/org/libsdl/app/"
cp -f "$SRC_DIR"/src/com/valvesoftware/*.java "$JAVA_OUT/com/valvesoftware/"
cp -f "$SRC_DIR"/src/me/nillerusr/*.java "$JAVA_OUT/me/nillerusr/"

# Copy upstream resources without overwriting our own strings.xml / ic_launcher.xml
cp -rn "$SRC_DIR"/res/. "$RES_OUT"/ 2>/dev/null || true

# Upstream's res/ ships a drawable/ic_launcher.png and values/build_info.xml that
# collide with our ic_launcher.xml and the last_commit string in strings.xml,
# which makes AAPT2 fail with "Duplicate resources". Drop the upstream copies.
rm -f "$RES_OUT/drawable/ic_launcher.png" "$RES_OUT/values/build_info.xml"

if [ -f "$SRC_DIR/assets/extras_dir.vpk" ]; then
    cp -f "$SRC_DIR/assets/extras_dir.vpk" "$ASSETS_OUT/extras_dir.vpk"
fi

# Point every upstream R import at our namespace
find "$JAVA_OUT" -name '*.java' -print0 | xargs -0 sed -i \
    -e 's/com\.valvesoftware\.source\.R/com.insurgency.tutorial.R/g' \
    -e 's/import com\.valvesoftware\.source\.R;//g'

echo "Launcher Java layer synced into $JAVA_OUT"
