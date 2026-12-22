@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
set PATH=D:\Qt\6.11.2\msvc2022_64\bin;%PATH%
cd /d "%~dp0.."
set OUT=build\KDesk
if not exist %OUT% mkdir %OUT%
copy /y app\release\Moonlight.exe %OUT%\KDesk.exe >nul || copy /y build\app\release\Moonlight.exe %OUT%\KDesk.exe >nul
copy /y libs\windows\lib\x64\*.dll %OUT% >nul
for /r build %%f in (AntiHooking.dll) do if exist "%%f" copy /y "%%f" %OUT% >nul
copy /y app\SDL_GameControllerDB\gamecontrollerdb.txt %OUT% >nul
windeployqt --dir %OUT% --release --qmldir app\gui --no-opengl-sw --no-sql %OUT%\KDesk.exe
for /d %%d in ("%VCToolsRedistDir%x64\Microsoft.VC*.CRT") do copy /y "%%d\*.dll" %OUT% >nul
