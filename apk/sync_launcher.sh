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

# Bring in the upstream resources. strings.xml now lives upstream and is patched
# in-place below (our own copy was removed to avoid AAPT duplicate resources).
cp -rf "$SRC_DIR"/res/. "$RES_OUT"/

# Upstream ships PNG launcher icons that would shadow our vector ic_launcher.xml.
# Keep values/build_info.xml: the launcher Java reads R.string.last_commit and
# R.string.deploy_branch from it (the old local strings.xml that duplicated
# last_commit is gone, so there is no longer any AAPT duplicate-resource clash).
find "$RES_OUT" -name 'ic_launcher.png' -delete

# Override a few strings for this standalone tutorial build.
python3 - "$RES_OUT" <<'PY'
import os, re, sys

res = sys.argv[1]

def patch(path, overrides):
    if not os.path.isfile(path):
        return
    s = open(path, encoding="utf-8").read()
    for k, v in overrides.items():
        val = v.replace("'", "\\'")
        pat = re.compile(r'(<string name="%s"[^>]*>)(.*?)(</string>)' % re.escape(k), re.S)
        if pat.search(s):
            s = pat.sub(lambda m: m.group(1) + val + m.group(3), s)
        else:
            s = s.replace("</resources>", '    <string name="%s">%s</string>\n</resources>' % (k, val))
    open(path, "w", encoding="utf-8").write(s)

default_overrides = {
    "srceng_app_name": "Insurgency Tutorial",
    "srceng_launcher_error": "Engine error",
    "srceng_launcher_error_find_gameinfo":
        "Game data not found in /sdcard/Android/data/com.insurgency.tutorial/files",
    "srceng_launcher_error_no_permission": "Storage permission denied",
    "srceng_launcher_error_test_write": "Cannot write to path: ",
    "srceng_launcher_set": "Set directory",
    "srceng_launcher_ok": "OK",
}
patch(os.path.join(res, "values", "strings.xml"), default_overrides)

# Translated variants: keep upstream wording, only force the app name.
for d in ("values-zh-rCN", "values-zh-rTW", "values-ru"):
    p = os.path.join(res, d, "strings.xml")
    patch(p, {"srceng_app_name": "Insurgency Tutorial"})
    p2 = os.path.join(res, d, "string.xml")
    patch(p2, {"srceng_app_name": "Insurgency Tutorial"})
print("strings patched")
PY

if [ -f "$SRC_DIR/assets/extras_dir.vpk" ]; then
    cp -f "$SRC_DIR/assets/extras_dir.vpk" "$ASSETS_OUT/extras_dir.vpk"
fi

# Point every upstream R import at our namespace
find "$JAVA_OUT" -name '*.java' -print0 | xargs -0 sed -i \
    -e 's/com\.valvesoftware\.source\.R/com.insurgency.tutorial.R/g' \
    -e 's/import com\.valvesoftware\.source\.R;//g'

echo "Launcher Java layer synced into $JAVA_OUT"
