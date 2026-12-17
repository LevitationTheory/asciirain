@echo off
rem Builds ASCII Rain for Windows 11 (x64) against a checkout of https://github.com/resolume/ffgl
rem Usage (from "x64 Native Tools Command Prompt for VS 2022"):
rem     build_windows.bat C:\path\to\ffgl
setlocal
if "%~1"=="" ( echo Usage: build_windows.bat C:\path\to\ffgl & exit /b 1 )
set SDK=%~1
set HERE=%~dp0
if not exist "%SDK%\source\lib\FFGLSDK.h" ( echo "%SDK%" does not look like the ffgl SDK & exit /b 1 )

mkdir "%SDK%\source\plugins\AsciiRain" 2>nul
copy /Y "%HERE%..\AsciiRain.cpp"        "%SDK%\source\plugins\AsciiRain\" >nul
copy /Y "%HERE%..\AsciiRain.h"          "%SDK%\source\plugins\AsciiRain\" >nul
copy /Y "%HERE%..\AsciiRainShader.h"    "%SDK%\source\plugins\AsciiRain\" >nul
copy /Y "%HERE%AsciiRain.vcxproj"       "%SDK%\build\windows\" >nul
copy /Y "%HERE%FFGLPlugins.def"         "%SDK%\build\windows\" >nul

msbuild "%SDK%\build\windows\AsciiRain.vcxproj" /p:Configuration=Release /p:Platform=x64 /m /v:m
if errorlevel 1 ( echo BUILD FAILED & exit /b 1 )

set OUT=%SDK%\build\binaries\x64\Release\AsciiRain.dll
if not exist "%OUT%" set OUT=%SDK%\binaries\x64\Release\AsciiRain.dll
echo.
echo Built: %OUT%
echo Copy it to "%USERPROFILE%\Documents\Resolume Arena\Extra Effects\" (or Resolume Avenue) and restart Resolume.
endlocal
