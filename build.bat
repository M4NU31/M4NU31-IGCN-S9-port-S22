@echo off
rem Builds the suite from this checkout, no fixed paths.
rem   build.bat                  all five projects
rem   build.bat gameserver clientdll ...   only the ones named (gameserver, connectserver, dataserver, chatserver, clientdll)
rem Output: bin\ (servers, x64) and bin\client\IGC.dll (Win32). Requirements: see BUILD.md.
setlocal EnableExtensions
set "ROOT=%~dp0"
rem LuaJIT's build step (client DLL) calls msvcbuild.bat by bare name: needs the current folder in the search path
set NoDefaultCurrentDirectoryInExePath=

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto novs
set "VSDIR="
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR goto novs
set "VCVARS=%VSDIR%\VC\Auxiliary\Build\vcvarsall.bat"
echo Visual Studio: %VSDIR%

rem Some machines have a stub "C:\Program Files\Windows Kits\10" (App Certification Kit only) that MSBuild picks
rem for the Universal CRT; point it at the real SDK when that one is in Program Files (x86).
set "UCRT_ARG="
if exist "%ProgramFiles(x86)%\Windows Kits\10\Include\" set UCRT_ARG="/p:UCRTContentRoot=%ProgramFiles(x86)%\Windows Kits\10\\"

if "%~1"=="" (
    set "TARGETS=gameserver connectserver dataserver chatserver clientdll"
) else (
    set "TARGETS=%*"
)

set FAILED=
for %%t in (%TARGETS%) do call :target %%t || call set "FAILED=%%FAILED%% %%t"
if defined FAILED (
    echo.
    echo FAILED:%FAILED%
    exit /b 1
)
echo.
echo Done. Servers in "%ROOT%bin", client DLL in "%ROOT%bin\client".
exit /b 0

:target
rem Debug for the servers: their Release configurations combine /ZI with /GL and do not link.
if /i "%~1"=="gameserver"    call :msbuild x64 "src\GameServer\GameServer.vcxproj" Debug x64 & exit /b
if /i "%~1"=="connectserver" call :msbuild x64 "src\ConnectServer\ConnectServer.vcxproj" Debug x64 & exit /b
if /i "%~1"=="dataserver"    call :msbuild x64 "src\DataServer\DataServer.vcxproj" Release x64 & exit /b
if /i "%~1"=="chatserver"    call :msbuild x64 "src\ChatServer\ChatServer.vcxproj" Release x64 & exit /b
if /i "%~1"=="clientdll"     call :msbuild x86 "src\ClientDLL\IGC_DLL.vcxproj" Release Win32 & exit /b
echo Unknown target "%~1" (use gameserver, connectserver, dataserver, chatserver or clientdll)
exit /b 1

:msbuild
rem %1 = vcvarsall architecture, %2 = project, %3 = configuration, %4 = platform
echo.
echo === %~2 (%3 %4)
setlocal
call "%VCVARS%" %1 >nul || exit /b 1
msbuild "%ROOT%%~2" /m /nologo /v:minimal /p:Configuration=%3 /p:Platform=%4 %UCRT_ARG%
endlocal & exit /b %errorlevel%

:novs
echo Visual Studio with the C++ tools was not found (see BUILD.md).
exit /b 1
