# KDesk

**English** · [Français](README.fr.md)

Your Windows PC on your phone, tablet or another PC, with AnyDesk-style controls.
KDesk is a personal fork of Moonlight ([iOS](https://github.com/moonlight-stream/moonlight-ios), [Android](https://github.com/moonlight-stream/moonlight-android), [PC](https://github.com/moonlight-stream/moonlight-qt)).

## You need

- A PC running [Sunshine](https://github.com/LizardByte/Sunshine)
- **iPhone or iPad**: iOS 15 or later and [SideStore](https://sidestore.io)
- **Android**: 5.0 or later (the Android version is new and little tested)
- **Windows**: 10 or 11, 64-bit

## Install

First, install Sunshine on the PC to control and create its login.
Then, everything is on the [**Releases**](../../releases) page.

### Android

1. Download `KDesk.apk` ("KDesk Android").
2. Open it on the phone and allow the installation.

### iPhone and iPad

1. Download `KDesk.ipa` ("KDesk iPhone").
2. Open it with SideStore.

### Windows

1. Download `KDesk-PC-Setup-….exe` ("KDesk Windows") and run it.
2. If Windows says "Windows protected your PC": **More info**, then **Run anyway** (the program isn't signed).

## Connect

1. Open KDesk on the same network as the PC.
2. Tap your PC. KDesk shows a PIN.
3. Type the PIN in Sunshine (`https://localhost:47990`, **PIN** tab).
4. On a computer, that's it: clicking the PC shows its screen. On a phone, tap **Desktop** or any app. Tapping what is already running resumes it; press and hold to quit it.

## In a session, on a computer

A thin line at the top of the picture opens the bar: screens 1, 2 and 3, paste, full screen, keep the bar open, close.
Alt+Tab and the Windows key act on the controlled PC. `Ctrl+Alt+Shift+Z` gives the mouse and keyboard back to your computer.

## In a session, on a phone

| Do this | To |
|---|---|
| Swipe from the **left or right** edge, keep your finger down, slide to a bubble, release | Use the menu |
| Choose the last bubble, **Close session** | Disconnect |
| Pinch | Zoom |
| Tap with three fingers | Middle click |
| Tap, touch again and slide (trackpad mode) | Drag a window |

The phone can be held upright or sideways.
If you switch apps, you come back to the same PC screen (iOS keeps the session open for about 30 seconds, then restarts it; Android reconnects).

The menu has:

- **Remote monitor**: screen 1, 2 or 3 of the PC
- **Keyboard and gamepad**: keyboard, on-screen gamepad, paste the phone's text on the PC
- **Free mouse (for games)**: on Desktop, the pointer otherwise stays on the screen you see
- **Actions**: Task Manager, Alt+Tab, Start menu, File Explorer, show desktop, lock, close window
- **Session settings**: statistics
- **Close session**

The menu labels are in French.

## Build

GitHub Actions builds every app, no Mac needed: [iOS](.github/workflows/ci.yml) (unsigned IPA), [Android](.github/workflows/android.yml) (APK, code in [`android/`](android)) and [Windows](.github/workflows/windows.yml) (code in [`pc/`](pc/KDESK.md)).

## License

[GPLv3](LICENSE.txt), like Moonlight. All the streaming work is [Moonlight's](https://github.com/moonlight-stream).
KDesk is not affiliated with Moonlight or AnyDesk.
