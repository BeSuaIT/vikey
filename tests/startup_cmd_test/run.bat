@echo off
rem Build and run the startup registration string tests with MSVC Build Tools.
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

set APP=%ROOT%\Sources\OpenKey\win32\OpenKey\OpenKey
set ENG=%ROOT%\Sources\OpenKey\engine

cl /nologo /utf-8 /EHsc /W3 /O2 /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS /Fe:"%OUT%\startup_cmd_test.exe" /Fo:"%OUT%\\" ^
  "%~dp0startup_cmd_test.cpp" ^
  "%APP%\OpenKeyHelper.cpp" ^
  "%ENG%\Engine.cpp" ^
  "%ENG%\Vietnamese.cpp" ^
  "%ENG%\Macro.cpp" ^
  "%ENG%\SmartSwitchKey.cpp" ^
  "%ENG%\ConvertTool.cpp" ^
  user32.lib shell32.lib advapi32.lib version.lib urlmon.lib gdi32.lib || exit /b 1

"%OUT%\startup_cmd_test.exe"
exit /b %ERRORLEVEL%
