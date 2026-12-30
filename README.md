# Dualink

**English** · [日本語](README.ja.md) · [한국어](README.ko.md) · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [Français](README.fr.md)

[Website](https://dualink.riyo.me/) · [Builds](https://github.com/DualinkHQ/Dualink/actions) · [Releases](https://github.com/DualinkHQ/Dualink/releases)

Dualink is **free and open source**. Watch both 3DS screens on your PC or use the handheld as a wireless touchpad and controller. Connect both devices to the same trusted network.

[Download Dualink](https://dualink.riyo.me/download/) for Windows x64 and your homebrew-ready 3DS. Choose the CIA for the HOME Menu or the 3DSX for Homebrew Launcher. The Windows installer defaults to English. Dualink opens in the language you choose during installation. Select **System** under **Language** to follow Windows.

## First connection

1. Open [Dualink on Windows](docs/install.md) and [Dualink on your console](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md). Keep both on the same trusted LAN.
2. Choose **Play on PC** on the 3DS. Open your game from the HOME Menu, then choose **3DS Mirroring** on the computer. Dualink fills in the IP address for a paired console. You can also enter it manually without a PIN. Streaming requires Luma3DS v13 or later with the 3GX loader. To control the game from the PC, enable InputRedirection in Rosalina and press F8 in the viewer.
3. **Control PC** starts pairing or waits for a previously paired device. Choose Control PC on the console too. Enter the four-digit PIN on first use and approve the console on the PC. The selected display is shared automatically after approval. Audio and input remain separate permissions. Ctrl+Shift+F12 stops all sessions.
4. Leave full screen with Esc, F11 or the Return button shown on mouse movement. In Device only mode, right-drag to move and use the wheel to resize.
5. NTR and Luma traffic is unencrypted. Do not expose these services to the internet.

## 3DS Mirroring and controls

Try **3DS Mirroring → 3D device**. The [console view](docs/console.md) puts live screens on one of six rotating models. Set the two case colors, choose a lid angle, or use a transparent device-only window. On Controller, click a physical button to edit the PC assignment. Use matching desktop and handheld builds for open/closed reporting.

**PC remote → Low latency** is enabled by default. It targets up to 60 fps, adapting compression and detail on the PC. During sharing, compare the sent and decoded rates. Frame round trip includes encoding, transport, decoding and the reply, excluding the display refresh. Turn off Low latency for manual limits. Actual rates depend on capture, Wi-Fi and console performance.

Edit both shortcut pages in Action panel. In Files, choose a PC folder, connect a console and drag files between the two lists or use the directional transfer button. The PC folder can be changed without reconnecting. Only direct children are shared.

## Updates and Windows setup

The installer opens Dualink's setup screen for language, automatic updates, sign-in startup, the desktop shortcut and closing to the system tray. The tray menu can reopen the window, stop sharing or exit. Closing to the tray keeps an active session running. Automatic updates download in the background and apply on exit. The handheld checks on its home screen. Choose **Updates → Install update** to apply a verified CIA or replace the running 3DSX. See [release and recovery notes](docs/updates.md).

## PC remote display

Update both apps. Choose the display before connecting. Sharing starts on an authorized PC remote connection. Turn off **Share picture** to pause for this session. On the 3DS, use **View** to fit, fill, zoom, follow the pointer or pan. To use the previous and next monitor buttons, enable **Allow 3DS to switch monitors** on the PC. Switching is limited to whole monitors for this session. If PC control is allowed without an app restriction, the pointer moves to the new display's center.

## Language and motion

Choose **Settings → Language** on the PC, or **Language** on the 3DS home screen or Settings tab. Each device remembers its own choice of English, 日本語, 한국어, 简体中文, 繁體中文 or Français. The handheld uses its system language on first launch and falls back to English.

On the PC, use the arrow keys and Enter to navigate the HOME Menu. Turn off **Settings → Animations** to stop the moving sky and transitions. A small [fallback font](licenses/Noto.txt) is bundled for systems without CJK fonts. To refresh the subset after editing translations, use `python scripts/ui-font.py path/to/NotoSansCJKjp-Regular.otf` with fonttools 4.65.0 and the [same pinned font as the handheld](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md#display-language).

## Multiple devices

Use **Add device** on Home for each additional console. Pair with a PIN or save an IP for viewing only. Select the device before reconnecting. **Manage** renames or removes that console. Switching ends the current session after confirmation and disables input and sharing. Pairing keys, addresses, case colors and shared folders are kept per device.

## Compatibility

| Target | Conditions |
| --- | --- |
| New 3DS / XL, New 2DS XL | JPEG fallback, experimental H.264 trial through MVD, extra controls if available |
| Old 3DS / XL, 2DS | JPEG and controller mode. Streaming performance varies by game |
| Windows 11 x64 | MSVC, Qt Quick, WASAPI loopback, SendInput for non-elevated targets |
| macOS 13+ | Allow screen recording and Accessibility. Unsigned builds |
| Linux | X11/XTest for input, PulseAudio monitor, optional uinput. Wayland capture depends on the portal. XTest injection disabled there |

Dualink is independent of Nintendo. It installs no drivers. Optional Windows virtual pad support checks for an existing system ViGEm client and driver. The retired driver is not included. DS, DSiWare and GBA compatibility modes are outside 3DS Mirroring.

## Build

Windows x64, PowerShell 7, Visual Studio Desktop C++, Windows SDK, Python 3.10+, CMake 3.28+, Ninja, official Qt 6.8.3 MSVC 2022 x64. Run from the repository root.

```powershell
./scripts/setup.ps1
./scripts/build.ps1
./scripts/check.ps1
./scripts/dev.ps1
./scripts/package.ps1
```

For other desktop systems set `CMAKE_PREFIX_PATH` to the Qt prefix and run `cmake --preset desktop`, `cmake --build --preset desktop`, `ctest --preset desktop`, `cmake --install out/pc`. Linux needs X11, Xtst, PulseAudio development packages. [CI](https://github.com/DualinkHQ/Dualink/blob/main/.github/workflows/desktop.yml) lists exact dependencies. The shared protocol uses C++17 and desktop targets use C++20. DevkitARM is a separate build in [apps/3ds](https://github.com/DualinkHQ/Dualink/tree/main/apps/3ds). Build from there with `make` in the documented devkitPro environment.

More details: [Test results](docs/verification.md), [wire protocol](docs/wire.md), [Viewer](docs/viewer.md), [handheld](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md), [handheld validation](docs/3ds-verification.md). Use `./apps/3ds/build.ps1` for the WSL build or follow the pinned container instructions.

The desktop application and shared protocol are [MIT](LICENSE). The handheld application is [GPL-2.0-only](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/LICENSING.md). Third-party terms are in [licenses](licenses) and the [handheld notices](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/third_party/NOTICE.md).
