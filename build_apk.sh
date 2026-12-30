#!/usr/bin/env bash
# Package the compiled source-engine .so files into a launchable Android APK.
# Run on Linux (or WSL2) after build_android.sh has produced $SRCENG_OUT/*.so.
set -euo pipefail

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
APK_DIR="$PROJECT_DIR/apk"
SRCENG_OUT="${SRCENG_OUT:-$PROJECT_DIR/dist/srceng}"
ABI="${ABI:-arm64-v8a}"
GRADLE="${GRADLE:-gradle}"
JNI_OUT="$APK_DIR/app/src/main/jniLibs/$ABI"

if [ ! -d "$SRCENG_OUT" ]; then
    echo "ERROR: $SRCENG_OUT not found. Run build_android.sh first." >&2
    exit 1
fi

if ! command -v "$GRADLE" >/dev/null 2>&1; then
    echo "ERROR: gradle not found. Install Gradle 7.4.2 or open $APK_DIR in Android Studio." >&2
    echo "       You can also set GRADLE=/path/to/gradle" >&2
    exit 1
fi

mkdir -p "$JNI_OUT"
find "$SRCENG_OUT" -maxdepth 3 -type f -name '*.so' -exec cp -f {} "$JNI_OUT"/ \;

for req in libSDL2.so liblauncher.so libengine.so libclient.so libserver.so; do
    if [ ! -f "$JNI_OUT/$req" ]; then
        echo "ERROR: required native library missing: $req" >&2
        exit 1
    fi
done

bash "$APK_DIR/sync_launcher.sh"

echo "=== Native libraries for $ABI ==="
ls -lh "$JNI_OUT"/*.so

echo "=== Building APK ==="
(cd "$APK_DIR" && "$GRADLE" -PTARGET_ABI="$ABI" assembleDebug --no-daemon)

APK_OUT="$APK_DIR/app/build/outputs/apk/debug/app-debug.apk"
echo "=== APK ready ==="
ls -lh "$APK_OUT"

echo "=== Next steps ==="
echo "1) adb install -r \"$APK_OUT\""
echo "2) bash install_data.sh   (copies 5.33 GB game data to /sdcard/Android/data/com.insurgency.tutorial/files)"
echo "3) adb shell am start -n com.insurgency.tutorial/.InsTutorialLauncher"
echo "4) adb logcat -s InsTutorialLauncher SRCAPK SDL SourceEngine"

if [ "${INSTALL:-0}" = "1" ]; then
    adb install -r "$APK_OUT"
fi
if [ "${LAUNCH:-0}" = "1" ]; then
    adb shell am force-stop com.insurgency.tutorial
    adb shell am start -n com.insurgency.tutorial/.InsTutorialLauncher
fi
