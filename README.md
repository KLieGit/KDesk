# KDesk

**English** · [Français](README.fr.md)

Your Windows PC on your iPhone or iPad, with AnyDesk-style controls.
KDesk is a personal fork of [Moonlight iOS](https://github.com/moonlight-stream/moonlight-ios).

## You need

- An iPhone or iPad on **iOS 15** or later
- A PC running [Sunshine](https://github.com/LizardByte/Sunshine)
- [SideStore](https://sidestore.io) on the iPhone or iPad
- A free GitHub account (to download the app)

No Android version yet.

## Install

1. Install Sunshine on the PC and create its login.
2. On this page, open **Actions**, then the latest successful run on the `anydesk` branch.
3. Download the **KDesk** file at the bottom and unzip it: you get `KDesk.ipa`.
4. Open `KDesk.ipa` with SideStore.

## Connect

1. Open KDesk on the same network as the PC.
2. Tap your PC. KDesk shows a PIN.
3. Type the PIN in Sunshine (`https://localhost:47990`, **PIN** tab).
4. Tap **Desktop** or any app.

## In a session

| Do this | To |
|---|---|
| Swipe from the **right** edge, keep your finger down, slide to a bubble, release | Use the menu |
| Swipe from the **left** edge | Disconnect |
| Tap with three fingers | Open or close the keyboard |

The menu has:

- **Remote monitor**: screen 1, 2 or 3 of the PC
- **Keyboard and gamepad**: keyboard, on-screen gamepad
- **Actions**: Task Manager, Alt+Tab, Start menu, File Explorer, show desktop, lock, close window
- **Session settings**: statistics
- **Close session**

The menu labels are in French.

## Build

Every push builds an unsigned IPA with [GitHub Actions](.github/workflows/ci.yml). No Mac needed.

## License

[GPLv3](LICENSE.txt), like Moonlight. All the streaming work is [Moonlight's](https://github.com/moonlight-stream).
KDesk is not affiliated with Moonlight or AnyDesk.
