@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /EHsc /std:c++17 /I..\moonlight-common-c\moonlight-common-c\src test_screenkeys.cpp /Fo:out\ /Fe:out\test_screenkeys.exe || exit /b 1
out\test_screenkeys.exe
cl /nologo /EHsc /std:c++17 /utf-8 /DUNICODE test_screenbar.cpp ..\app\kdesk\screenbar.cpp user32.lib gdi32.lib /Fo:out\ /Fe:out\test_screenbar.exe || exit /b 1
out\test_screenbar.exe
