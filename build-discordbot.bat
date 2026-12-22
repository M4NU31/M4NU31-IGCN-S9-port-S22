@echo off
rem Builds IGC.DiscordBot (Release x64) into bin\. Same requirements as BUILD.md.
setlocal EnableExtensions
set "ROOT=%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto novs
set "VSDIR="
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR goto novs
set "UCRT_ARG="
if exist "%ProgramFiles(x86)%\Windows Kits\10\Include\" set UCRT_ARG="/p:UCRTContentRoot=%ProgramFiles(x86)%\Windows Kits\10\\"
call "%VSDIR%\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul || exit /b 1
msbuild "%ROOT%src\DiscordBot\DiscordBot.vcxproj" /m /nologo /v:minimal /p:Configuration=Release /p:Platform=x64 %UCRT_ARG%
exit /b %errorlevel%
:novs
echo Visual Studio with the C++ tools was not found (see BUILD.md).
exit /b 1
