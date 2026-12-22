@echo off
set PATH=%PATH%;C:\Program Files (x86)\Microsoft Visual Studio\Installer
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /EHsc /std:c++17 /I..\moonlight-common-c\moonlight-common-c\src test_screenkeys.cpp /Fo:out\ /Fe:out\test_screenkeys.exe || exit /b 1
out\test_screenkeys.exe || exit /b 1
cl /nologo /EHsc /std:c++17 /utf-8 /DUNICODE test_screenbar.cpp user32.lib gdi32.lib comctl32.lib /Fo:out\ /Fe:out\test_screenbar.exe || exit /b 1
out\test_screenbar.exe || exit /b 1
set PATH=%CD%\..\libs\windows\lib\x64;%PATH%
cl /nologo /EHsc /std:c++17 /utf-8 /DUNICODE /I..\libs\windows\include\x64\SDL2 /I..\libs\windows\include\x64 test_fullscreen.cpp user32.lib gdi32.lib comctl32.lib ..\libs\windows\lib\x64\SDL2.lib /Fo:out\ /Fe:out\test_fullscreen.exe || exit /b 1
out\test_fullscreen.exe || exit /b 1
set PATH=D:\Qt\6.11.2\msvc2022_64\bin;%PATH%
cl /nologo /EHsc /std:c++17 /Zc:__cplusplus /permissive- /MD /ID:\Qt\6.11.2\msvc2022_64\include /ID:\Qt\6.11.2\msvc2022_64\include\QtCore test_directapp.cpp D:\Qt\6.11.2\msvc2022_64\lib\Qt6Core.lib /Fo:out\ /Fe:out\test_directapp.exe || exit /b 1
set QT_QPA_PLATFORM=offscreen
set QT_QPA_FONTDIR=C:\Windows\Fonts
cl /nologo /EHsc /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /MD /ID:\Qt\6.11.2\msvc2022_64\include /ID:\Qt\6.11.2\msvc2022_64\include\QtCore /ID:\Qt\6.11.2\msvc2022_64\include\QtGui test_overlaybar.cpp ..\app\kdesk\overlaybar.cpp D:\Qt\6.11.2\msvc2022_64\lib\Qt6Core.lib D:\Qt\6.11.2\msvc2022_64\lib\Qt6Gui.lib /Fo:out\ /Fe:out\test_overlaybar.exe || exit /b 1
out\test_overlaybar.exe || exit /b 1
out\test_directapp.exe || exit /b 1
set QT_QPA_PLATFORM=offscreen
set QT_QPA_FONTDIR=C:\Windows\Fonts
cl /nologo /EHsc /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /MD /ID:\Qt\6.11.2\msvc2022_64\include /ID:\Qt\6.11.2\msvc2022_64\include\QtCore /ID:\Qt\6.11.2\msvc2022_64\include\QtGui test_overlaybar.cpp ..\app\kdesk\overlaybar.cpp D:\Qt\6.11.2\msvc2022_64\lib\Qt6Core.lib D:\Qt\6.11.2\msvc2022_64\lib\Qt6Gui.lib /Fo:out\ /Fe:out\test_overlaybar.exe || exit /b 1
out\test_overlaybar.exe || exit /b 1
set QT_QPA_PLATFORM=offscreen
set QT_FORCE_STDERR_LOGGING=1
set QT_QUICK_CONTROLS_STYLE=Material
D:\Qt\6.11.2\msvc2022_64\bin\qmltestrunner.exe -input qml\tst_direct.qml -import qml\stubs
