@echo off
rem Build and run the key rules unit tests with MSVC Build Tools.
setlocal
set OUT=%~dp0build
if not exist "%OUT%" mkdir "%OUT%"

set VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VSINSTALL=%%i
if not defined VSINSTALL (
  echo Visual Studio C++ Build Tools not found.
  exit /b 1
)
call "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat" >nul

cl /nologo /utf-8 /EHsc /W3 /O2 /Fe:"%OUT%\key_rules_test.exe" /Fo:"%OUT%\\" "%~dp0key_rules_test.cpp" || exit /b 1

"%OUT%\key_rules_test.exe"
exit /b %ERRORLEVEL%
