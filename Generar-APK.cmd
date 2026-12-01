@echo off
setlocal
set "ENGINE=%ProgramFiles%\Epic Games\UE_5.8\Engine"
set "PROJECT=%~dp0Unreal\MonumentoPazXR.uproject"
if not defined ANDROID_HOME set "ANDROID_HOME=%LOCALAPPDATA%\Android\Sdk"
set "ANDROID_SDK_ROOT=%ANDROID_HOME%"
if not defined NDKROOT set "NDKROOT=%ANDROID_HOME%\ndk\27.2.12479018"
if not defined JAVA_HOME set "JAVA_HOME=%ProgramFiles%\Java\jdk-17"
set "ARCHIVE=%~dp0Unreal\Saved\Android"
set "OUTPUT=%~dp0Monumento-a-la-Paz-XR.apk"
if not exist "%ENGINE%\Build\BatchFiles\RunUAT.bat" goto :error
if not exist "%PROJECT%" goto :error
if not exist "%NDKROOT%\source.properties" goto :error
if not exist "%JAVA_HOME%\bin\java.exe" goto :error
call "%ENGINE%\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%PROJECT%" -unrealexe="%ENGINE%\Binaries\Win64\UnrealEditor-Cmd.exe" -nop4 -unattended -utf8output -platform=Android -cookflavor=ETC2 -clientconfig=Development -map=/Game/AR/L_PruebaAR -build -skipbuildeditor -cook -stage -pak -package -archive -archivedirectory="%ARCHIVE%" -nocompileuat -ubtargs=-NoUBA -AdditionalCookerOptions=-forcerecook=false
if errorlevel 1 goto :error
copy /y "%ARCHIVE%\Android_ETC2\MonumentoPazXR-arm64.apk" "%OUTPUT%" >nul
if errorlevel 1 goto :error
echo APK disponible en la carpeta del proyecto.
pause
exit /b 0

:error
echo No se pudo generar el APK. Revisa el mensaje de Unreal y las rutas de Android y Java.
pause
exit /b 1
