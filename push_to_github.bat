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
set /p GHUSER="Enter your GitHub username: "
if "%GHUSER%"=="" goto :NOUSER

set "REPO=https://github.com/%GHUSER%/ins-tutorial-apk.git"
git branch -M main
git remote remove origin 2>nul
git -c http.sslVerify=false remote add origin "%REPO%"

echo.
echo Pushing to %REPO% ...
echo When Git asks for a password, paste your Personal Access Token.
echo.
git -c http.sslVerify=false push -u origin main
if errorlevel 1 goto :FAILED

echo.
echo === SUCCESS ===
echo Watch the build at:
echo   https://github.com/%GHUSER%/ins-tutorial-apk/actions
echo Download artifact "ins-tutorial-apk" when the run finishes.
echo.
pause
exit /b 0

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
