@echo off
setlocal

rem Visual Studio 2022 or Build Tools 2022 with the v143 toolset is required
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "MSBUILD="
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"

if not exist "%VSWHERE%" goto notfound

for /f "usebackq delims=" %%i in (`vswhere.exe -latest -products * -version "[17.0,18.0)" -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do set "MSBUILD=%%i"

if not defined MSBUILD goto notfound

"%MSBUILD%" "%~dp0digitalwall.sln" -m:4 -verbosity:minimal -property:Configuration=Release -property:Platform=x64
if errorlevel 1 exit /b 1

echo.
echo Done: %~dp0bin\64\digitalwall.exe
exit /b 0

:notfound
echo Visual Studio 2022 Build Tools were not found.
exit /b 1
