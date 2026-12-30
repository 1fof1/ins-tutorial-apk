@echo off
title Push Insurgency Tutorial to GitHub
cd /d "%~dp0"

echo ============================================================
echo   Insurgency Tutorial - Cloud APK Build (GitHub Actions)
echo ============================================================
echo.
echo Before running, create an EMPTY public repository named
echo "ins-tutorial-apk" on https://github.com/new
echo.

set "GIT="
for /f "delims=" %%i in ('where git 2^>nul') do if not defined GIT set "GIT=%%i"
if not defined GIT (
    for /d %%d in ("%USERPROFILE%\.workbuddy\binaries\PortableGit\versions\*") do (
        if exist "%%d\mingw64\bin\git.exe" set "GIT=%%d\mingw64\bin\git.exe"
    )
)
if not defined GIT if exist "%ProgramFiles%\Git\cmd\git.exe" set "GIT=%ProgramFiles%\Git\cmd\git.exe"
if not defined GIT goto :NOGIT
echo Using git: %GIT%

set /p GHUSER="Enter your GitHub username: "
if "%GHUSER%"=="" goto :NOUSER

set "REPO=https://github.com/%GHUSER%/ins-tutorial-apk.git"
"%GIT%" add -A
"%GIT%" commit -m "Sync build fixes" 2>nul
"%GIT%" branch -M main
"%GIT%" remote remove origin 2>nul
"%GIT%" -c http.sslVerify=false remote add origin "%REPO%"

echo.
echo Pushing to %REPO% ...
echo When Git asks for a password, paste your Personal Access Token.
echo.
"%GIT%" -c http.sslVerify=false push -u origin main
if errorlevel 1 goto :FAILED

echo.
echo === SUCCESS ===
echo Watch the build at:
echo   https://github.com/%GHUSER%/ins-tutorial-apk/actions
echo Download artifact "ins-tutorial-apk" when the run finishes.
echo.
pause
exit /b 0

:NOGIT
echo.
echo === GIT NOT FOUND ===
echo Expected PortableGit at:
echo   %USERPROFILE%\.workbuddy\binaries\PortableGit\versions\*\mingw64\bin\git.exe
echo.
pause
exit /b 1

:NOUSER
echo No username entered.
pause
exit /b 1

:FAILED
echo.
echo === PUSH FAILED ===
echo Checklist:
echo   1. The empty repo "ins-tutorial-apk" must already exist on GitHub.
echo   2. Password must be a Personal Access Token with "repo" scope.
echo   3. Check your network connection to github.com.
echo.
pause
exit /b 1
