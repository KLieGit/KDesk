@echo off
rem Visual Studio and Qt, here or on GitHub. Set QT_ROOT_DIR if Qt is somewhere else.
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
set VSDIR=
for /f "usebackq delims=" %%i in (`vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR echo Visual Studio C++ tools not found& exit /b 1
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not defined QT_ROOT_DIR set "QT_ROOT_DIR=D:\Qt\6.11.2\msvc2022_64"
if not exist "%QT_ROOT_DIR%\bin\qmake.exe" echo Qt not found in %QT_ROOT_DIR%& exit /b 1
set "PATH=%QT_ROOT_DIR%\bin;%PATH%"
