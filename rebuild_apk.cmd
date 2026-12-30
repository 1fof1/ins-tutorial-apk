@echo off
chcp 65001 >nul
setlocal EnableExtensions
set "WSL_UTF8=1"
set "PROJ=/mnt/c/Users/Lenovo/WorkBuddy/2026-12-30-12-12-17/ins_tutorial"

set "DISTRO="
for /f "usebackq tokens=*" %%D in (`wsl.exe -l -q 2^>nul`) do (
    echo %%D | findstr /i "Ubuntu" >nul && if not defined DISTRO set "DISTRO=%%D"
)
if not defined DISTRO (
    echo [WSL] 没有检测到 Ubuntu 发行版，请先在终端执行 wsl -l -v 确认。
    pause
    exit /b 1
)
echo [WSL] 使用发行版: %DISTRO%
echo [WSL] 重新打包 APK（只跑 Gradle，不重编引擎，约 1-2 分钟）...
wsl.exe -d "%DISTRO%" -- bash -lc "cd '%PROJ%' && export ANDROID_HOME=/opt/android-sdk ANDROID_SDK_ROOT=/opt/android-sdk JAVA_HOME=/usr/lib/jvm/java-11-openjdk-amd64 GRADLE=/opt/gradle-7.4.2/bin/gradle && bash build_apk.sh > .work/apk_build_local.log 2>&1; RC=$?; echo GRADLE_RC=$RC; tail -15 .work/apk_build_local.log; exit $RC"
set "RC=%ERRORLEVEL%"
echo.
if "%RC%"=="0" (
    echo [WSL] 打包成功，APK 已更新。
) else (
    echo [WSL] 打包失败，退出码 %RC%，把上面的输出发给我。
)
pause
exit /b %RC%
