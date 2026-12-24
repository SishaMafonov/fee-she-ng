@echo off
setlocal
set "editor=%ProgramFiles%\Epic Games\UE_4.27\Engine\Binaries\Win64\UE4Editor.exe"
if not exist "%editor%" (
    echo Unreal Engine 4.27 was not found. Open IceFishing.uproject in your editor.
    pause
    exit /b 1
)
if not exist "%~dp0Binaries\Win64\UE4Editor-IceFishing.dll" (
    echo Build IceFishingEditor first. See README.md for instructions.
    pause
    exit /b 1
)
start "" "%editor%" "%~dp0IceFishing.uproject" -game -windowed -ResX=1280 -ResY=720 -dx11 -NoSplash %*
