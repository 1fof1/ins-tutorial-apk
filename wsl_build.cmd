@echo off
chcp 65001 >nul
setlocal EnableExtensions
set "PROJ=/mnt/c/Users/Lenovo/WorkBuddy/2026-12-30-12-12-17/ins_tutorial"

set "DISTRO="
for /f "usebackq tokens=*" %%D in (`wsl.exe -l -q 2^>nul`) do (
    echo %%D | findstr /i "Ubuntu" >nul && if not defined DISTRO set "DISTRO=%%D"
)
if not defined DISTRO (
    echo [WSL] 没有检测到 Ubuntu 发行版。
    echo       请先完成 Ubuntu-22.04 的安装/注册，例如在管理员终端运行：
    echo         wsl --install -d Ubuntu-22.04 --web-download
    echo       或者导入 rootfs：wsl --import Ubuntu22 C:/wsl/Ubuntu22 ^<rootfs.tar.gz^> --version 2
    pause
    exit /b 1
)
set "DISTRO=%DISTRO: =%"
echo [WSL] 使用发行版: %DISTRO%
echo [WSL] 进入 Ubuntu 并执行 build_all_wsl.sh（首次会安装 clang-11/NDK/SDK/Gradle，需要输入 sudo 密码）
wsl.exe -d "%DISTRO%" -- bash -lc "cd '%PROJ%' && bash build_all_wsl.sh"
set "RC=%ERRORLEVEL%"
echo.
if "%RC%"=="0" (
    echo [WSL] 构建流程结束，退出码 0。
) else (
    echo [WSL] 构建失败，退出码 %RC%。把上面的输出发给我。
)
pause
exit /b %RC%
