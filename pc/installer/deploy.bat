@echo off
call "%~dp0env.bat" || exit /b 1
cd /d "%~dp0.."
set OUT=build\KDesk
if not exist %OUT% mkdir %OUT%
copy /y build\app\release\Moonlight.exe %OUT%\KDesk.exe >nul || exit /b 1
copy /y libs\windows\lib\x64\*.dll %OUT% >nul || exit /b 1
for /r build %%f in (AntiHooking.dll) do if exist "%%f" copy /y "%%f" %OUT% >nul
copy /y app\SDL_GameControllerDB\gamecontrollerdb.txt %OUT% >nul
windeployqt --dir %OUT% --release --qmldir app\gui --no-opengl-sw --no-sql %OUT%\KDesk.exe || exit /b 1
for /d %%d in ("%VCToolsRedistDir%x64\Microsoft.VC*.CRT") do copy /y "%%d\*.dll" %OUT% >nul
