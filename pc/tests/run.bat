@echo off
call "%~dp0..\installer\env.bat" || exit /b 1
cd /d "%~dp0"
if not exist out mkdir out
cl /nologo /EHsc /std:c++17 /I..\moonlight-common-c\moonlight-common-c\src test_screenkeys.cpp /Fo:out\ /Fe:out\test_screenkeys.exe || exit /b 1
out\test_screenkeys.exe || exit /b 1
cl /nologo /EHsc /std:c++17 /utf-8 /DUNICODE test_screenbar.cpp user32.lib gdi32.lib comctl32.lib /Fo:out\ /Fe:out\test_screenbar.exe || exit /b 1
out\test_screenbar.exe || exit /b 1
set PATH=%CD%\..\libs\windows\lib\x64;%PATH%
cl /nologo /EHsc /std:c++17 /utf-8 /DUNICODE /I..\libs\windows\include\x64\SDL2 /I..\libs\windows\include\x64 test_fullscreen.cpp user32.lib gdi32.lib comctl32.lib ..\libs\windows\lib\x64\SDL2.lib /Fo:out\ /Fe:out\test_fullscreen.exe || exit /b 1
out\test_fullscreen.exe || exit /b 1
cl /nologo /EHsc /std:c++17 /Zc:__cplusplus /permissive- /MD /I%QT_ROOT_DIR%\include /I%QT_ROOT_DIR%\include\QtCore test_directapp.cpp %QT_ROOT_DIR%\lib\Qt6Core.lib /Fo:out\ /Fe:out\test_directapp.exe || exit /b 1
out\test_directapp.exe || exit /b 1
set QT_QPA_PLATFORM=offscreen
set QT_QPA_FONTDIR=C:\Windows\Fonts
cl /nologo /EHsc /std:c++17 /Zc:__cplusplus /permissive- /utf-8 /MD /I%QT_ROOT_DIR%\include /I%QT_ROOT_DIR%\include\QtCore /I%QT_ROOT_DIR%\include\QtGui test_overlaybar.cpp ..\app\kdesk\overlaybar.cpp %QT_ROOT_DIR%\lib\Qt6Core.lib %QT_ROOT_DIR%\lib\Qt6Gui.lib /Fo:out\ /Fe:out\test_overlaybar.exe || exit /b 1
out\test_overlaybar.exe || exit /b 1
set QT_FORCE_STDERR_LOGGING=1
set QT_QUICK_CONTROLS_STYLE=Material
qmltestrunner.exe -input qml\tst_direct.qml -import qml\stubs
