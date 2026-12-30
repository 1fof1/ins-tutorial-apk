@echo off
setlocal
set "PKG=com.insurgency.tutorial"
set "REMOTE=/sdcard/Android/data/%PKG%/files"
if "%SRCENG_OUT%"=="" set "SRCENG_OUT=%~dp0dist\srceng"

if not exist "%SRCENG_OUT%\insurgency\gameinfo.txt" (
    echo ERROR: %SRCENG_OUT%\insurgency\gameinfo.txt missing
    echo Run: python pack_assets.py --slim --out "%SRCENG_OUT%"
    exit /b 1
)

adb shell mkdir -p "%REMOTE%"
echo Pushing insurgency/ ...
adb push "%SRCENG_OUT%\insurgency" "%REMOTE%/"
echo Pushing platform/ ...
adb push "%SRCENG_OUT%\platform" "%REMOTE%/"
if exist "%SRCENG_OUT%\dxsupport.cfg" adb push "%SRCENG_OUT%\dxsupport.cfg" "%REMOTE%/"

echo Data deployed. Launch:
echo adb shell am start -n %PKG%/.InsTutorialLauncher
endlocal
