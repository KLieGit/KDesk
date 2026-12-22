@echo off
call "%~dp0env.bat" || exit /b 1
set CL=/MP
if not exist "%~dp0..\build" mkdir "%~dp0..\build"
cd /d "%~dp0..\build"
qmake ..\moonlight-qt.pro CONFIG+=release || exit /b 1
rem nmake doesn't notice a new logo: have it built in again every time
if exist app\release\Moonlight_resource.res del app\release\Moonlight_resource.res
nmake /nologo release || exit /b 1
