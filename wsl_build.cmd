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
    echo [WSL] 没有检测到 Ubuntu 发行版。
    echo       先确认在终端执行过: wsl -l -v
    pause
    exit /b 1
)
echo [WSL] 使用发行版: %DISTRO%
echo [WSL] 进入 Ubuntu 并执行 build_all_wsl.sh（首次会装 clang-11/NDK/SDK/Gradle，可能需要 10-25 分钟）
wsl.exe -d "%DISTRO%" -- bash -lc "cd '%PROJ%' && TUNA_APT=1 bash build_all_wsl.sh"
set "RC=%ERRORLEVEL%"
echo.
if "%RC%"=="0" (
    echo [WSL] 构建流程结束，退出码 0。
) else (
    echo [WSL] 构建失败，退出码 %RC%。把上面的输出发给我。
)
pause
exit /b %RC%
