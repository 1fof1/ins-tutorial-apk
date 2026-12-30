#!/usr/bin/env bash
# One-shot pipeline inside Ubuntu 22.04 WSL2:
# toolchain -> engine + ins_tutorial .so -> APK -> adb install -> launch -> logcat
set -euo pipefail

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$PROJECT_DIR"

if [ "${SKIP_SETUP:-0}" != "1" ]; then
    echo "=== [1/4] Toolchain setup ==="
    bash "$PROJECT_DIR/setup_wsl2.sh"
fi

echo "=== [2/4] Build engine + ins_tutorial + APK ==="
# Keep the large engine checkout + object files on the Linux ext4 disk: building
# inside /mnt/c (9p) is dramatically slower than $HOME.
export REPO_DIR="${REPO_DIR:-$HOME/source-engine}"
export SKIP_ASSETS="${SKIP_ASSETS:-1}"
export ANDROID_NDK_HOME="${ANDROID_NDK_HOME:-/opt/android-ndk-r10e}"
export ANDROID_HOME="${ANDROID_HOME:-/opt/android-sdk}"
export ANDROID_SDK_ROOT="${ANDROID_SDK_ROOT:-/opt/android-sdk}"
export JAVA_HOME="${JAVA_HOME:-/usr/lib/jvm/java-11-openjdk-amd64}"
export GRADLE="${GRADLE:-/opt/gradle-7.4.2/bin/gradle}"
export PATH=/usr/lib/llvm-11/bin:/opt/gradle-7.4.2/bin:$PATH
bash "$PROJECT_DIR/build_android.sh"

APK_OUT="$PROJECT_DIR/apk/app/build/outputs/apk/debug/app-debug.apk"
echo "=== APK built: $APK_OUT ==="

# WSL2 can invoke the Windows adb.exe directly (same USB server as Windows).
ADB="${ADB:-}"
if [ -z "$ADB" ]; then
    for c in /mnt/e/VRmoo/adb/adb.exe /mnt/c/platform-tools/adb.exe; do
        if [ -x "$c" ]; then ADB="$c"; break; fi
    done
fi
if [ -z "$ADB" ]; then
    ADB="$(command -v adb || true)"
fi

if [ -z "$ADB" ]; then
    echo "=== adb not found; install APK manually on Windows: ==="
    echo "adb install -r \"$APK_OUT\""
    echo "adb shell am start -n com.insurgency.tutorial/.InsTutorialLauncher"
    exit 0
fi

echo "=== [3/4] Install APK via $ADB ==="
"$ADB" devices -l
"$ADB" install -r "$APK_OUT"

echo "=== [4/4] Launch tutorial ==="
"$ADB" shell am force-stop com.insurgency.tutorial
"$ADB" logcat -c
"$ADB" shell am start -n com.insurgency.tutorial/.InsTutorialLauncher

LOG_DIR="$PROJECT_DIR/.work"
mkdir -p "$LOG_DIR"
echo "=== Capturing 25s logcat to $LOG_DIR/logcat_first_run.log ==="
timeout 25 "$ADB" logcat -v threadtime > "$LOG_DIR/logcat_first_run.log" 2>&1 || true
grep -iE "InsTutorialLauncher|ValveActivity2|SDL|LauncherMain|FATAL|AndroidRuntime|ERROR|unknown entity|gameinfo" "$LOG_DIR/logcat_first_run.log" | tail -60 || true
echo "=== Done ==="
