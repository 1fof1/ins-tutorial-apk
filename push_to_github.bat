@echo off
setlocal
cd /d "%~dp0"

set /p GHUSER="GitHub username: "
if "%GHUSER%"=="" exit /b 1

set "REPO=https://github.com/%GHUSER%/ins-tutorial-apk.git"
git branch -M main
git remote remove origin 2>nul
git -c http.sslVerify=false remote add origin "%REPO%"

echo Pushing to %REPO% ...
git -c http.sslVerify=false push -u origin main
if errorlevel 1 (
    echo.
    echo Push failed. Checklist:
    echo   1. Create an EMPTY public repository named "ins-tutorial-apk" on GitHub first.
    echo   2. When Git asks for a password, use a Personal Access Token with "repo" scope.
    echo   3. If you prefer, upload this folder with GitHub Desktop instead.
    exit /b 1
)

echo.
echo Pushed. Watch the build at:
echo   https://github.com/%GHUSER%/ins-tutorial-apk/actions
echo When it finishes, open the workflow run and download artifact "ins-tutorial-apk".
endlocal
