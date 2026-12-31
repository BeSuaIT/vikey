@echo off
rem Build and run the headless engine simulator with MSVC Build Tools.
setlocal
set ROOT=%~dp0..\..
set OUT=%~dp0build
if not exist "%OUT%" mkdir "%OUT%"

set VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VSINSTALL=%%i
if not defined VSINSTALL (
  echo Visual Studio C++ Build Tools not found.
  exit /b 1
)
call "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat" >nul

rem Note: keep the project's default language standard (C++14). With C++17,
rem `using namespace std;` in DataType.h clashes with Windows' `byte` typedef.
cl /nologo /utf-8 /EHsc /W3 /O2 /Fe:"%OUT%\engine_sim.exe" /Fo:"%OUT%\\" ^
  "%~dp0engine_sim.cpp" ^
  "%ROOT%\Sources\OpenKey\engine\Engine.cpp" ^
  "%ROOT%\Sources\OpenKey\engine\Vietnamese.cpp" ^
  "%ROOT%\Sources\OpenKey\engine\Macro.cpp" ^
  "%ROOT%\Sources\OpenKey\engine\SmartSwitchKey.cpp" ^
  "%ROOT%\Sources\OpenKey\engine\ConvertTool.cpp" || exit /b 1

"%OUT%\engine_sim.exe"
exit /b %ERRORLEVEL%
