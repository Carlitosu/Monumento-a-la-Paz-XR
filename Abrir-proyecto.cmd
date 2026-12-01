@echo off
setlocal
set "EDITOR=%ProgramFiles%\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe"
set "PROJECT=%~dp0Unreal\MonumentoPazXR.uproject"
if not exist "%EDITOR%" (
    echo Abre el proyecto MonumentoPazXR.uproject con Unreal Engine 5.8.
    pause
    exit /b 1
)
start "" "%EDITOR%" "%PROJECT%" -ExecCmds="py abrir_ventanas.py" -AbsLog="%TEMP%\MonumentoPazXR-Editor.log" -LogCmds="LogDesktopPlatform Warning"
