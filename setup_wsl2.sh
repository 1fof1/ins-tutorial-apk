#!/usr/bin/env bash
# Run once inside Ubuntu 22.04 on WSL2 after `wsl --install -d Ubuntu-22.04`.
# Installs the exact toolchain required by nillerusr/source-engine Android builds
# plus the Android SDK components needed by AGP 7.3.1 to assemble the APK.
set -euo pipefail

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ANDROID_SDK=/opt/android-sdk
CMDLINE_ZIP=commandlinetools-linux-11076708_latest.zip

if [ "${TUNA_APT:-0}" = "1" ]; then
    echo "=== Switch apt sources to TUNA (jammy amd64) ==="
    sudo tee /etc/apt/sources.list >/dev/null <<'EOF'
deb https://mirrors.tuna.tsinghua.edu.cn/ubuntu/ jammy main restricted universe multiverse
deb https://mirrors.tuna.tsinghua.edu.cn/ubuntu/ jammy-updates main restricted universe multiverse
deb https://mirrors.tuna.tsinghua.edu.cn/ubuntu/ jammy-backports main restricted universe multiverse
deb https://mirrors.tuna.tsinghua.edu.cn/ubuntu/ jammy-security main restricted universe multiverse
EOF
    sudo rm -f /etc/apt/sources.list.d/ubuntu.sources
fi

echo "=== apt packages ==="
sudo apt-get update
sudo apt-get install -y git python3 unzip wget curl openjdk-11-jdk openjdk-17-jdk clang-11 lld-11 llvm-11-tools libc6-i386 lib32stdc++6 lib32z1

# Ubuntu 22.04 ships only /usr/bin/python3; waf's `#!/usr/bin/env python`
# shebang needs a `python` on PATH.
if ! command -v python >/dev/null 2>&1; then
    sudo ln -sf /usr/bin/python3 /usr/local/bin/python
fi

# Ubuntu's clang-11 package installs /usr/bin/clang-11 but not an unversioned 'clang'.
sudo ln -sf /usr/bin/clang-11 /usr/local/bin/clang
if [ -x /usr/bin/clang++-11 ]; then
    sudo ln -sf /usr/bin/clang++-11 /usr/local/bin/clang++
fi
if [ -x /usr/bin/ld.lld-11 ]; then
    sudo ln -sf /usr/bin/ld.lld-11 /usr/local/bin/ld.lld
fi
if [ -x /usr/bin/llvm-objcopy-11 ]; then
    sudo ln -sf /usr/bin/llvm-objcopy-11 /usr/local/bin/llvm-objcopy
fi
# waf checks for an executable 'llvm-strip' during Android configure.
if ! command -v llvm-strip >/dev/null 2>&1; then
    if [ ! -x /usr/bin/llvm-strip-11 ]; then
        sudo apt-get install -y llvm-11-tools
    fi
    for cand in /usr/bin/llvm-strip-11 /usr/bin/llvm-strip-14 /usr/bin/llvm-strip-15 /usr/bin/llvm-strip; do
        if [ -x "$cand" ]; then
            sudo ln -sf "$cand" /usr/local/bin/llvm-strip
            break
        fi
    done
fi

echo "=== Android NDK r10e (1.06 GB, resumable) ==="
if [ ! -d /opt/android-ndk-r10e ]; then
    NDK_ZIP=/tmp/ndk-r10e.zip
    # curl -C - resumes a partially downloaded /tmp/ndk-r10e.zip (e.g. after a
    # stalled wget); retry a few times so a dropped connection does not abort.
    for attempt in 1 2 3 4; do
        echo "  downloading NDK (attempt $attempt) ..."
        if curl -fL -C - --retry 5 --retry-delay 3 --connect-timeout 30 \
             -o "$NDK_ZIP" \
             https://dl.google.com/android/repository/android-ndk-r10e-linux-x86_64.zip; then
            break
        fi
        echo "  attempt $attempt failed, retrying..."
        sleep 3
    done
    ls -l "$NDK_ZIP"
    sudo unzip -q -o "$NDK_ZIP" -d /opt
    rm -f "$NDK_ZIP"
fi
ls -d /opt/android-ndk-r10e >/dev/null || { echo "ERROR: NDK not extracted to /opt/android-ndk-r10e"; exit 1; }

echo "=== Android SDK command-line tools + platform 33 + build-tools ==="
# sdkmanager 11076708 requires JDK 17; AGP 7.3.1 builds with JDK 11.
export JAVA_HOME=/usr/lib/jvm/java-17-openjdk-amd64
if [ ! -x "$ANDROID_SDK/cmdline-tools/latest/bin/sdkmanager" ]; then
    sudo mkdir -p "$ANDROID_SDK/cmdline-tools"
    curl -fL --retry 5 --retry-delay 3 -o /tmp/cmdline-tools.zip "https://dl.google.com/android/repository/$CMDLINE_ZIP"
    sudo unzip -q /tmp/cmdline-tools.zip -d "$ANDROID_SDK/cmdline-tools"
    sudo mv "$ANDROID_SDK/cmdline-tools/cmdline-tools" "$ANDROID_SDK/cmdline-tools/latest"
    rm -f /tmp/cmdline-tools.zip
fi
sudo chown -R "$(id -u):$(id -g)" "$ANDROID_SDK"
yes | "$ANDROID_SDK/cmdline-tools/latest/bin/sdkmanager" --licenses >/dev/null 2>&1 || true
"$ANDROID_SDK/cmdline-tools/latest/bin/sdkmanager" \
    "platform-tools" "platforms;android-33" "build-tools;30.0.3"

echo "sdk.dir=$ANDROID_SDK" > "$PROJECT_DIR/apk/local.properties"

export JAVA_HOME=/usr/lib/jvm/java-11-openjdk-amd64

echo "=== Gradle 7.4.2 (Tencent mirror) ==="
if [ ! -d /opt/gradle-7.4.2 ]; then
    curl -fL --retry 5 --retry-delay 3 -o /tmp/gradle.zip https://mirrors.cloud.tencent.com/gradle/gradle-7.4.2-bin.zip
    sudo unzip -q /tmp/gradle.zip -d /opt
    rm -f /tmp/gradle.zip
fi

cat >> "$HOME/.bashrc" <<'EOF'
export ANDROID_NDK_HOME=/opt/android-ndk-r10e
export ANDROID_HOME=/opt/android-sdk
export ANDROID_SDK_ROOT=/opt/android-sdk
export JAVA_HOME=/usr/lib/jvm/java-11-openjdk-amd64
export PATH=/usr/lib/llvm-11/bin:/opt/gradle-7.4.2/bin:$PATH
export GRADLE=/opt/gradle-7.4.2/bin/gradle
EOF

export ANDROID_NDK_HOME=/opt/android-ndk-r10e
export ANDROID_HOME=/opt/android-sdk
export ANDROID_SDK_ROOT=/opt/android-sdk
export JAVA_HOME=/usr/lib/jvm/java-11-openjdk-amd64
export PATH=/usr/lib/llvm-11/bin:/opt/gradle-7.4.2/bin:$PATH
export GRADLE=/opt/gradle-7.4.2/bin/gradle

echo "=== toolchain check ==="
clang --version | head -2
"$GRADLE" --version | grep -E "Gradle|JVM"
java -version 2>&1 | head -2
ls "$ANDROID_SDK/platforms/android-33/android.jar"
ls -d "$ANDROID_NDK_HOME"/toolchains/llvm-3.6/prebuilt/linux-x86_64/bin/clang 2>/dev/null || true

echo "=== Ready. Next: ==="
echo "cd $PROJECT_DIR"
echo "bash build_all_wsl.sh"
