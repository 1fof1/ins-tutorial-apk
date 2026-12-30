#!/usr/bin/env bash
set -euo pipefail

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_DIR="${REPO_DIR:-$PROJECT_DIR/source-engine}"
ENGINE_URL="${ENGINE_URL:-https://github.com/nillerusr/source-engine.git}"
SRCENG_OUT="${SRCENG_OUT:-$PROJECT_DIR/dist/srceng}"
ANDROID_ARCH="${ANDROID_ARCH:-aarch64}"
ASSET_SRC="${ASSET_SRC:-E:/SteamLibrary/steamapps/common/insurgency2}"
# WSL2 path fallback: Windows drive E: mounts at /mnt/e
if [ ! -f "$ASSET_SRC/insurgency/gameinfo.txt" ] && [ -f "/mnt/e/SteamLibrary/steamapps/common/insurgency2/insurgency/gameinfo.txt" ]; then
    ASSET_SRC="/mnt/e/SteamLibrary/steamapps/common/insurgency2"
fi

if [ -z "${ANDROID_NDK_HOME:-}" ]; then
    echo "ERROR: set ANDROID_NDK_HOME to Android NDK r10e" >&2
    exit 1
fi

if ! command -v clang >/dev/null 2>&1; then
    echo "ERROR: Clang 11 must be on PATH (wiki requirement)" >&2
    exit 1
fi

if [ "$ANDROID_ARCH" = "aarch64" ]; then
    WAF_ARCH="aarch64"
elif [ "$ANDROID_ARCH" = "armeabi-v7a-hard" ]; then
    WAF_ARCH="armeabi-v7a-hard"
else
    echo "ERROR: ANDROID_ARCH must be aarch64 or armeabi-v7a-hard" >&2
    exit 1
fi

if [ ! -d "$REPO_DIR/.git" ]; then
    git clone --recursive --depth 1 "$ENGINE_URL" "$REPO_DIR"
fi

cd "$REPO_DIR"

# Insert the ins_tutorial game target into the upstream games dict.
# Done structurally (not via line-numbered patch) so upstream wscript changes
# cannot break the build.
register_game() {
    python3 - "$1" "$2" <<'PY'
import sys, re
path, entry = sys.argv[1], sys.argv[2]
s = open(path, encoding='utf-8').read()
if 'ins_tutorial' in s:
    sys.exit(0)
i = s.index('games = {')
m = re.search(r'\n\}', s[i:])
if not m:
    raise SystemExit('games dict closing brace not found in ' + path)
pos = i + m.start()
head = s[:pos].rstrip('\n').splitlines()
if head and not head[-1].rstrip().endswith(','):
    head[-1] = head[-1].rstrip() + ','
s = '\n'.join(head) + '\n    ' + entry + ',\n' + s[pos:]
open(path, 'w', encoding='utf-8').write(s)
PY
}
register_game game/server/wscript "'ins_tutorial': ['server_base.vpc', 'server_ins_tutorial.vpc']"
register_game game/client/wscript "'ins_tutorial': ['client_base.vpc', 'client_ins_tutorial.vpc']"

cp "$PROJECT_DIR/vpc/server_ins_tutorial.vpc" game/server/
cp "$PROJECT_DIR/vpc/client_ins_tutorial.vpc" game/client/
cp "$PROJECT_DIR/src/shared/ins_tutorial_shared.h" game/shared/
cp "$PROJECT_DIR/src/server/ins_tutorial_server.cpp" game/server/
cp "$PROJECT_DIR/src/client/ins_tutorial_client.cpp" game/client/

./waf configure -T release --togles \
    --android="$WAF_ARCH,host,21" \
    --prefix="$SRCENG_OUT" \
    --build-games=ins_tutorial --enable-opus || {
        echo "=== waf configure failed; config.log tail ===" >&2
        tail -120 build/config.log >&2 || true
        exit 1
    }

./waf build -j"$(nproc)"
./waf install

if [ "${SKIP_ASSETS:-0}" != "1" ]; then
    python3 "$PROJECT_DIR/pack_assets.py" --src "$ASSET_SRC" --out "$SRCENG_OUT" --slim
fi

echo "=== Installed libraries ==="
find "$SRCENG_OUT" -maxdepth 3 -type f -name '*.so' -print0 | xargs -0 ls -lh 2>/dev/null | head -40 || true

echo "=== Launch args (set by APK) ==="
echo "-game insurgency +map training +exec ins_tutorial.cfg"

if [ "${SKIP_APK:-0}" != "1" ]; then
    bash "$PROJECT_DIR/build_apk.sh"
else
    echo "SKIP_APK=1: APK packaging skipped."
fi
