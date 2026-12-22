# KDesk PC (Windows and Linux)

Moonlight PC ([moonlight-qt](https://github.com/moonlight-stream/moonlight-qt) v6.2.0, its
submodules copied in) with a KDesk home screen and a screen-switching bar (`app/kdesk/`).
The controlled PC runs Sunshine.

## Build

Needs Visual Studio 2022 Build Tools, Qt 6.11 (msvc2022_64) and, for the installer, Inno Setup.

1. `./setup-deps.ps1` fetches Moonlight's prebuilt libraries into `libs/`.
2. From a Qt MSVC prompt, in a `build` folder: `qmake ..\moonlight-qt.pro CONFIG+=release`, then `nmake release`.
3. `installer\deploy.bat` gathers `KDesk.exe` and its DLLs in `build\KDesk`.
4. `installer\make.ps1` builds the setup program. The version is in `installer\kdesk.iss`.

Tests of the screen bar: `tests\run.bat`.

## Linux

`.github/workflows/linux.yml` builds the AppImage on GitHub and starts it on several
distributions. For users: [LINUX.md](LINUX.md) (in French). There the bar is drawn over the
video (`app/kdesk/overlaybar.cpp`); `CONFIG+=kdesk-overlay-bar` builds that one on Windows.
