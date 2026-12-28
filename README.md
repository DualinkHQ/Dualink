# Dualink

[日本語](README.ja.md) · [Website](https://dualinkhq.github.io/Website/) · [Builds](https://github.com/DualinkHQ/Dualink/actions) · [Releases](https://github.com/DualinkHQ/Dualink/releases)

Dualink connects a PC and a Nintendo 3DS on a trusted LAN. The desktop app has a game viewer, PC remote, input profiles, action panel and folder transfer. Independent homebrew project. No affiliation with Nintendo.

Try **Game viewer → 3D device**. The [console view](docs/console.md) puts live screens on one of six rotating models. Set the two case colors, choose a lid angle, or use a transparent device-only window. On Controller, click a physical button to edit the PC assignment. Use matching desktop and handheld builds for open/closed reporting.

**0.0.1** is an unreleased, unsigned test build. Only software tests are available. Neither New nor Old hardware has been validated. See the [verification log](docs/verification.md) and [protocol](docs/wire.md).

## First session

1. Use [Windows setup](docs/install.md) or extract the entire Windows x64 portable archive and launch `bin/Dualink.exe`. Keep the Qt libraries alongside it. Use the game viewer's demo to check drawing and recording without a console.
2. For PC remote, put `Dualink.3dsx` in `sdmc:/3ds/Dualink/` in your existing homebrew environment. CIA is an alternative for compatible systems, check the title ID before installing. Close the running game.
3. Choose a private LAN adapter under Connections, select **Pair a device**, then select the PC on the handheld or enter its IPv4 address. Enter the displayed four-digit PIN and confirm on the PC within three minutes. Use the numeric keypad, including any leading zeros. Treat the console SD settings as private. Pairing a new console replaces the previous key.
4. Under PC remote, choose the source before enabling sharing. Turn on input and audio separately. Ctrl+Shift+F12 stops the host. Keep sensitive windows out of the capture. Restrict control to a foreground executable when appropriate. Use a dedicated empty subfolder for Files. Changing the share disconnects the peer.
5. **For a game running on the console**, leave the homebrew app. Use your existing compatible NTR-HR environment. Select the console address and model, then open Game viewer. Enable Luma InputRedirection separately. These external protocols lack Dualink authentication. Only use them on an isolated, trusted LAN. Do not forward ports.

| Target | Conditions |
| --- | --- |
| New 3DS / XL, New 2DS XL | JPEG fallback, experimental H.264 trial through MVD, extra controls if available |
| Old 3DS / XL, 2DS | JPEG and controller mode. Game streaming depends on the external runtime and title |
| Windows 11 x64 | MSVC, Qt Quick, WASAPI loopback, SendInput for non-elevated targets |
| macOS 13+ | Allow screen recording and Accessibility. Unsigned builds |
| Linux | X11/XTest for input, PulseAudio monitor, optional uinput. Wayland capture depends on the portal. XTest injection disabled there |

No driver is installed. Optional Windows virtual pad support checks for an existing system ViGEm client and driver. The retired driver is not included. DS, DSiWare and GBA compatibility modes are outside the game viewer's scope.

## Build

Windows x64, PowerShell 7, Visual Studio Desktop C++, Windows SDK, Python 3.10+, CMake 3.28+, Ninja, official Qt 6.8.3 MSVC 2022 x64. Run from the repository root.

```powershell
./scripts/setup.ps1
./scripts/build.ps1
./scripts/check.ps1
./scripts/dev.ps1
./scripts/package.ps1
```

For other desktop systems set `CMAKE_PREFIX_PATH` to the Qt prefix and run `cmake --preset desktop`, `cmake --build --preset desktop`, `ctest --preset desktop`, `cmake --install out/pc`. Linux needs X11, Xtst, PulseAudio development packages. [CI](.github/workflows/desktop.yml) lists exact dependencies. The shared protocol uses C++17 and desktop targets use C++20. DevkitARM is a separate build in [apps/3ds](apps/3ds). Build from there with `make` in the documented devkitPro environment.

More details: [Viewer](docs/viewer.md), [handheld](apps/3ds/README.md), [handheld validation](docs/3ds-verification.md). Use `./apps/3ds/build.ps1` for the WSL build or follow the pinned container instructions.

MIT for original code. Third-party licenses and corresponding source information are in [licenses](licenses), the console notices and the distribution. No telemetry, external game runtimes, keys or game data are bundled.
