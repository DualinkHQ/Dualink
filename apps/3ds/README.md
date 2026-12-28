# Dualink for 3DS

[日本語](../../docs/3ds.ja.md) · [Protocol](../../docs/wire.md) · [GPL-2.0-only](LICENSE) · [Licensing](LICENSING.md) · [Third-party notices](third_party/NOTICE.md)

Start Dualink and choose **Control PC** for remote desktop, buttons, panels and files. The same app also offers **Play on PC**, which writes the bundled NTR-HR 3.6 HR payloads to the SD card, loads NTR-HR with the bundled BootNTR loader and exits to HOME. Start the game from HOME; NTR-HR keeps capturing it. Loading needs Luma3DS v13 or newer with the 3GX loader, the same environment as BootNTR Selector v0.3.9.0. BootNTR Selector does not need to be installed.

The NTR-HR loader has not been tested on hardware. The 3DSX and CIA are unsigned homebrew builds. Use only in an existing compatible environment. If loading fails after system services were patched, Dualink asks to restart the console.

## Updates

On launch, Dualink checks GitHub Releases after a short idle period. **Updates** lets you disable automatic checks or check manually. Downloads are verified against a signed manifest. Confirm **Install update** before any replacement. CIA uses the SD application service for the current title only. 3DSX requires a launch path on the SD card and keeps the previous file as a .bak. Exit and reopen after installation. The in-app installer needs testing on hardware.

## Remote view

The **View** tab adjusts the PC image while sharing. Use Fit for the full desktop, Fill for the 3DS aspect ratio, +/− for zoom, and the arrows to pan manually. Follow tracks the mouse pointer. Switching monitors requires the per-session permission on the PC and is unavailable for window or region capture. Install both new builds to enable these controls.

## Display language

On first launch, Dualink uses the system language when supported. Choose **Language** on the home screen or in **Settings** to switch between English, 日本語, 한국어, 简体中文 and 繁體中文. The selection is stored on the SD card independently of the PC. B closes the list without changing the selection. The system keyboard still uses the console's regional input methods.

The app embeds a [Noto Sans CJK subset](third_party/NOTICE.md) in both formats. To rebuild it after editing the translations, download [NotoSansCJKjp-Regular.otf](https://raw.githubusercontent.com/notofonts/noto-cjk/main/Sans/OTF/Japanese/NotoSansCJKjp-Regular.otf) and run `python3 tools/ui_font.py path/to/NotoSansCJKjp-Regular.otf` with mkbcfnt 2.3.0 on PATH. The script checks the pinned source digest. Run it without arguments to check the bundled font offline.

## Installation

- **HOME Menu** — use `Dualink.cia` in an existing homebrew setup that accepts it. Check your installed titles before using the provisional ID **000400000FD41B00**. If it belongs to any other app, stop and use the 3DSX. No central registry guarantees that this ID is free. The product code and ID are in [app.rsf](assets/app.rsf).
- **Homebrew Launcher** — copy `Dualink.3dsx` to `sdmc:/3ds/Dualink/Dualink.3dsx`. The icon and title are embedded. NTR-HR loading depends on the 3DSX host's syscall permissions; if it fails, install the CIA.
- **Audio** — libctru's NDSP initialization must be able to use your own DSP component. No system content is distributed. If initialization fails, the client continues without requesting audio.

## Pairing and controls

Choose **Control PC** on the opening screen. B returns to the mode picker from the PC list.

After a failed connection, discovery restarts. If the list is empty, use Retry to try the previous address with a fresh PIN. TCP and TLS diagnostics identify the connection stage. Share only the error number, never the PIN. Switching to HOME stops the session. To quit from within the app, disconnect with START + SELECT and press START at the host menu.

1. On a trusted local network, open Dualink on the PC. Choose a private IPv4 interface and start pairing. Do not forward any ports.
2. Tap **Find PCs on LAN** to hear announcements on UDP 49381, then choose the correct host. Alternatively use **Enter IP**. Check the address before entering the displayed four-digit PIN. The desktop must approve the request. The console connects to TCP 49380 using TLS 1.2 with EC J-PAKE for pairing and a random 32-byte PSK on reconnect. It never falls back to plaintext.
3. Screen sharing starts automatically once authorized. Enable only the requested input, sound and folder permissions on the PC. To reconnect, press **Reconnect** with that PC listening. Pair again after a host address or key change.
4. **Pad** sends physical controls and touch input. Tap for a left click, hold Left or Right for a sustained press, use Drag to latch the left button, then Drop to release it. Move on the narrow right strip to scroll. Type opens the system keyboard. Available languages depend on the system region and the target application.
5. **Panel** has two pages of six actions configured on the PC. **Files** switches between the PC folder and the SD card. The arrow points to the destination. Select a name and confirm. The list displays at most 100 files per folder. After an interruption, refresh and retry from the start.
6. **Settings** switches video or controller mode, requests one of three profiles, pauses input, controls mute and changes language. Enable gyro on both devices, keep still and hold R on the pad to aim. Release R to stop and press again to recenter. While enabled, R is reserved for gyro use. Extra keys and C-stick require New hardware and IR service access.
7. Press **START + SELECT** to disconnect. B returns to the pad from another tab. START exits from the connection screen. After sleep or HOME, reconnect on the connection screen. A host input timeout also releases stale controls.

## Play on PC

NTR-HR captures game video on the console. Dualink on the PC receives and displays the stream. Dualink embeds the NTR-HR 3.6 HR payloads from the regular BootNTR Selector v0.3.9.0 package and loads them with a BootNTR-derived loader. The controller, PC remote and file transfers do not need NTR-HR.

1. For the automatic PC viewer handoff, first pair and connect with **Control PC**, then tap **Settings → Play on PC**. To launch without connecting, open the desktop viewer manually and choose **Play on PC** on the console's opening screen.
2. Keep the console open and the SD card inserted while Dualink writes the patched payloads to `sdmc:/3ds/Dualink/ntr/` and starts NTR-HR. When connected, it first releases input, sends an authenticated viewer request and ends the session. This grants no new PC permissions. A failed connection cannot trigger the desktop switch. Use the desktop viewer directly if necessary.
3. On success Dualink exits to HOME. Start your game from HOME. If NTR-HR is already running, Dualink exits to HOME without loading it again.
4. Loading requires Luma3DS v13 or newer with the 3GX loader. Old 3DS models run 3.6 HR in regular mode with limited streaming performance; Mode3 and other NTR versions are not included. If loading fails before patching, Dualink shows the error and can retry. If it fails after system services were patched, restart the console when prompted.
5. Dualink rewrites the seven payloads on each launch. NTR-HR keeps its own `ntr_settings.ini` in the same folder. The unmodified payload bytes, hashes, upstream sources and license texts are recorded in [source/ntr/README.md](source/ntr/README.md) and [third_party/NOTICE.md](third_party/NOTICE.md).

## Shared folder and pairing data

The PC stores the paired key separately. On the console, `sdmc:/3ds/Dualink/settings.bin` stores preferences and a 32-byte key without hardware-backed protection. Protect the SD card and never upload that file. Use **Forget PC** twice and revoke authorization on the desktop. Unreadable settings can be set aside and replaced by pairing again. Only files directly under `sdmc:/3ds/Dualink/Files/` are visible to the authorized PC. Use a dedicated folder. The FAT filesystem has no symlinks. Transfers reject reserved names, traversal, overwrites and files above 256 MiB. Each download uses temporary storage outside the shared folder, with a SHA-256 check before rename. A power loss may leave an unshared partial file.

### Model and lid reports

The authenticated client identifies the hardware family using the system model service. XL covers LL-region models. A failed query falls back to a family label. On folding models, Dualink checks the [binary shell state](https://github.com/devkitPro/libctru/blob/v2.7.0/libctru/include/3ds/services/ptmu.h) on connection, on sleep and wake, and approximately every 100 ms while active. It reports changes without estimating hinge angles or paint colors. A 3D model's displayed angle is illustrative.

Sleep and wake notifications without a confirmed contact reading remain distinct. The [original 2DS uses a sleep switch](https://en-americas-support.nintendo.com/app/answers/detail/a_id/1026/p/50) and sends only those lifecycle events. HOME and network loss never imply a lid change. Wi-Fi may stop before the report reaches the PC. After wake, explicitly reconnect for a new reading.

## Build

The console build is separate from CMake. Windows users can run `./apps/3ds/build.ps1` at the root of this checkout with PowerShell and WSL Ubuntu 24.04. Select another distro with `-Distro`. In Linux x86-64 use Python 3.12+, GNU make and either Docker or an installed devkitPro toolchain.

```sh
cd apps/3ds
bash tools/wsl-build.sh 2
cd build && sha256sum -c SHA256SUMS
```

With devkitPro already available and `DEVKITPRO` set, `make -j2 verify` builds and verifies the package. `make all` builds only the 3DSX. The output is `build/Dualink.3dsx` and `build/Dualink.cia`. On Linux, run `bash tools/host-test.sh` with GNU C++, sanitizers, Python 3.13+ and OpenSSL PSK support for the independent loopback checks and the NTR-HR payload relocation test. See the pinned [CI workflow](../../.github/workflows/handheld.yml).

| Build input | Pin |
| --- | --- |
| [devkitPro devkitARM](https://hub.docker.com/r/devkitpro/devkitarm) | 20260610, image digest in the workflow, r68, GCC 16.1.0 |
| Console libraries | libctru 2.7.0, citro2d 1.7.0, citro3d 1.7.1, 3ds-libjpeg-turbo 3.1.3 |
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls/releases/tag/mbedtls-3.6.8) | 3.6.8, dedicated client config, entropy from `sslcGenerateRandomData` |
| [Project CTR](https://github.com/3DSGuy/Project_CTR/releases) | makerom 0.19.0 (test target), ctrtool 1.3.0, Linux x86-64 |
| [3ds-bannertool](https://github.com/carstene1ns/3ds-bannertool/releases/tag/1.2.3) | 1.2.3, Linux x86-64, glibc 2.39+ |
| [xzn/BootNTR](https://github.com/xzn/BootNTR/tree/c38e48fe6a252f6071b87c0605be6c5a6fa89df1) | Loader source, `ntr_bins` commit `c38e48fe`, MIT |
| [xzn/ntr-hr](https://github.com/xzn/ntr-hr/releases/tag/v0.3.9.0) | NTR-HR 3.6 HR payloads from the regular BootNTR Selector v0.3.9.0 package, GPL-2.0. See [source/ntr/README.md](source/ntr/README.md) |

The build downloads pinned archives and verifies SHA-256 before use. The icon and banner are original. The banner contains only silence. The included AVC trial is a single synthetic white rectangle on blue, generated offline with FFmpeg. No encoder is bundled on the console. Build dependencies may embed varying ticket metadata, so calculate checksums on the actual packages being distributed.

## Hardware checks still needed

| Path | Implementation | Test on each model |
| --- | --- | --- |
| Old 3DS, 3DS XL, 2DS | 400×240 JPEG, 320×240 single-touch UI, physical controls, optional gyro and NDSP | Measure sustained frame rate, CPU, memory, audio underruns and battery. Check that MVD is never requested. |
| New 3DS, New 3DS XL, New 2DS XL | Same features plus conditional C-stick, ZL/ZR, and a hardware AVC trial | Confirm MVD service access, RGB565 colors, orientation and fallback. Repeat under both launch formats. |
| Keyboard and UI | Embedded UI font with system fallback for custom text and regional system keyboard | Check all five selections, wake, HOME and reconnection. |
| Lid | Binary PTM data on folding models, separate APT sleep / wake reports | Check real contact, sleep switch on original 2DS, and notification delivery before Wi-Fi stops. |
| Audio | PCM16LE mono at 24 kHz, two packets to prime, bounded NDSP ring | Test silence, gaps, mute, latency and device changes. |
| Files | SHA-256, one active transfer, 8 KiB chunks | Check free-space reporting, low space, same-name rejection, cancellation and retry on SD. |
| NTR-HR launch | Bundled 3.6 HR payloads, BootNTR-derived loader, extra system calls | On New and Old with Luma3DS v13+: write all seven payloads, load from HOME/CIA and 3DSX, start a game, switch games, check the PC stream and audio. Check already-running NTR-HR, missing 3GX loader, unsupported firmware, SD write failure, insufficient heap and the restart prompt after a forced load failure. |

For AVC the client uses linear memory and normalizes Annex B start codes for libctru. Pairing reports model capability without opening the decoder. Only a negotiated H.264 stream starts the local 400×240 trial and checks two sample pixels. The stream requires independent baseline IDRs. A failed picture requests a fresh JPEG negotiation. JPEG remains available on Old devices. The hardware paths and end-to-end latency remain unmeasured.
