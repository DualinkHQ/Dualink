# Dualink for 3DS

[日本語](../../docs/3ds.ja.md) · [Protocol](../../docs/wire.md) · [GPL-2.0-only](LICENSE) · [Licensing](LICENSING.md) · [Third-party notices](third_party/NOTICE.md)

Start Dualink and choose **Control PC** for remote desktop, buttons, panels and files. The standard build also offers **Play on PC** to hand off to an installed BootNTR Selector. Dualink runs in the foreground and exits before the game starts.

The selector handoff and first installation have not been tested on hardware. The 3DSX and CIA are unsigned homebrew builds. Use only in an existing compatible environment.

## Direct test build

`build/direct/Dualink.cia` and `build/direct/Dualink.3dsx` omit the installer and the launcher. The CIA does not request the AM user service. Installing this CIA replaces the standard Dualink app because both editions use the same title ID. It leaves other titles alone. Keep the standard CIA to return to the previous flow.

For games, an existing NTR-HR stream is required. Direct cannot start it after a reboot. **Game viewer** shows the console IP. Enter it on the PC to view an active stream. To notify a paired PC waiting for connections, select **Open viewer on PC**. From a connected session choose **Settings → Open viewer on PC**. Dualink releases controls, sends the viewer request and exits. A request does not confirm that the PC has received a picture.

Run `make direct` in the same build environment as the standard app. Then run `python3 tools/package.py --direct` and `python3 tools/verify.py --direct`. The WSL build includes both variants. The personal installer option cannot be combined with Direct.

## Installation

- **HOME Menu** — use `Dualink.cia` in an existing homebrew setup that accepts it. Check your installed titles before using the provisional ID **000400000FD41B00**. If it belongs to any other app, stop and use the 3DSX. No central registry guarantees that this ID is free. The product code and ID are in [app.rsf](assets/app.rsf).
- **Homebrew Launcher** — copy `Dualink.3dsx` to `sdmc:/3ds/Dualink/Dualink.3dsx`. The icon and title are embedded. Direct app switching depends on the loader's APT and AM access. If it reserves the exit target, open BootNTR Selector manually from HOME.
- **Audio** — libctru's NDSP initialization must be able to use your own DSP component. No system content is distributed. If initialization fails, the client continues without requesting audio.

## Pairing and controls

Choose **Control PC** on the opening screen. B returns to the mode picker from the PC list.

After a failed connection, discovery restarts. If the list is empty, use Retry to try the previous address with a fresh PIN. TCP and TLS diagnostics identify the connection stage. Share only the error number, never the PIN. Switching to HOME stops the session. To quit from within the app, disconnect with START + SELECT and press START at the host menu.

1. On a trusted local network, open Dualink on the PC. Choose a private IPv4 interface and start pairing. Do not forward any ports.
2. Tap **Find PCs on LAN** to hear announcements on UDP 49381, then choose the correct host. Alternatively use **Enter IP**. Check the address before entering the displayed four-digit PIN. The desktop must approve the request. The console connects to TCP 49380 using TLS 1.2 with EC J-PAKE for pairing and a random 32-byte PSK on reconnect. It never falls back to plaintext.
3. Enable only the requested input, capture, sound and folder permissions on the PC. To reconnect, press **Reconnect** with that PC listening. Pair again after a host address or key change.
4. **Pad** sends physical controls and touch input. Tap for a left click, hold Left or Right for a sustained press, use Drag to latch the left button, then Drop to release it. Move on the narrow right strip to scroll. Type opens the system keyboard. Available languages depend on the system region and the target application.
5. **Panel** has two pages of six actions configured on the PC. **Files** switches between the PC folder and the SD card. The arrow points to the destination. Select a name and confirm. The list displays at most 100 files per folder. After an interruption, refresh and retry from the start.
6. **Settings** switches video or controller mode, requests one of three profiles, pauses input, controls mute and changes language. Enable gyro on both devices, keep still and hold R on the pad to aim. Release R to stop and press again to recenter. While enabled, R is reserved for gyro use. Extra keys and C-stick require New hardware and IR service access.
7. Press **START + SELECT** to disconnect. B returns to the pad from another tab. START exits from the connection screen. After sleep or HOME, reconnect on the connection screen. A host input timeout also releases stale controls.

## Play on PC

BootNTR Selector starts NTR-HR, which captures game video on the console. Dualink on the PC receives and displays the stream. Neither component is required to use the controller, PC remote or file transfers. Standard Dualink packages omit the selector. The optional personal build below carries a copy for first-time setup. In both cases BootNTR Selector remains a separate HOME title.

1. For the automatic PC viewer handoff, first pair and connect with **Control PC**, then tap **Settings → Play on PC**. To launch without connecting, open the desktop viewer manually and choose **Play on PC** on the console's opening screen.
2. If the matching title is on the SD card, Dualink asks the system to open it. When connected, it first releases input, sends an authenticated game-view request and ends the session. This grants no new PC permissions. A failed connection cannot trigger the desktop switch. Use the desktop viewer directly if necessary.
3. If missing, the personal build offers **Install & open** directly. With the standard build, place the regular `BootNTRSelector-PabloMK7-Banner.cia` from the [NTR-HR v0.3.9.0 release](https://github.com/xzn/ntr-hr/releases/tag/v0.3.9.0) in `sdmc:/cias/` and choose **Play on PC** again. Dualink checks the file size and SHA-256 before asking for approval. Cancel or go back to leave the SD title list unchanged. Keep the SD card inserted. Mode3 and other packages are rejected.
4. On a New 3DS or New 2DS XL with the supported selector already configured, **Play on PC** makes **3.6 HR** the selector's default. Release the buttons and wait through its three-second countdown. This choice also applies when launching the selector from HOME. After setup, launch your game. Return to Dualink for PC control.

If prompted to choose a version, open the selector, finish any first-run setup and select **3.6 HR**. Dualink never creates the selector's configuration. It recognizes the regular NTR-HR v0.3.9.0 settings only, leaves unknown configurations alone and stores a first-change backup in `sdmc:/3ds/Dualink/selector-v0390.bak`. To pick another version, open the selector directly and press a button during its countdown. The next **Play on PC** request on a New system will prefer HR again. If NTR is already running, save your game and restart the console before switching versions.

The accepted file has 2,040,768 bytes and SHA-256 `eed19b0e5c9a47a0f17863bee70d3322b8ac536b98c566762880951e668be82d`. Dualink retains those checked bytes until the user confirms. The AM import is SD-only. A pending import, a title ID conflict or unavailable services block installation. Dualink never updates, deletes or replaces an existing title. For an already installed selector, the checks use SD title ID `000400000EB00000`, product code `CTR-P-BNTR` and title version `2263` (2.13.7). These metadata checks cannot attest to installed code. Use a trusted installation. If the system cannot switch applications, open the installed selector manually.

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

With devkitPro already available and `DEVKITPRO` set, `make -j2 verify` builds and verifies both packages. `make all` builds only the 3DSX. The output is `build/Dualink.3dsx` and `build/Dualink.cia`. On Linux, run `bash tools/host-test.sh` with GNU C++, sanitizers, Python 3.13+ and OpenSSL PSK support for the independent loopback checks. See the pinned [CI workflow](../../.github/workflows/handheld.yml).

For a personal copy with streaming setup, run `python3 tools/package.py --local-selector /path/to/BootNTRSelector-PabloMK7-Banner.cia` from this directory after building. It verifies the supplied installer, stores it in the CIA's read-only RomFS and checks the extracted bytes. Only `build/local/Dualink.cia` includes the installer. The regular packages and CI artifacts remain separate.

| Build input | Pin |
| --- | --- |
| [devkitPro devkitARM](https://hub.docker.com/r/devkitpro/devkitarm) | 20260610, image digest in the workflow, r68, GCC 16.1.0 |
| Console libraries | libctru 2.7.0, citro2d 1.7.0, citro3d 1.7.1, 3ds-libjpeg-turbo 3.1.3 |
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls/releases/tag/mbedtls-3.6.8) | 3.6.8, dedicated client config, entropy from `sslcGenerateRandomData` |
| [Project CTR](https://github.com/3DSGuy/Project_CTR/releases) | makerom 0.19.0 (test target), ctrtool 1.3.0, Linux x86-64 |
| [3ds-bannertool](https://github.com/carstene1ns/3ds-bannertool/releases/tag/1.2.3) | 1.2.3, Linux x86-64, glibc 2.39+ |

The build downloads pinned archives and verifies SHA-256 before use. The icon and banner are original. The banner contains only silence. The included AVC trial is a single synthetic white rectangle on blue, generated offline with FFmpeg. No encoder is bundled on the console. Build dependencies may embed varying ticket metadata, so calculate checksums on the actual packages being distributed.

## Hardware checks still needed

| Path | Implementation | Test on each model |
| --- | --- | --- |
| Old 3DS, 3DS XL, 2DS | 400×240 JPEG, 320×240 single-touch UI, physical controls, optional gyro and NDSP | Measure sustained frame rate, CPU, memory, audio underruns and battery. Check that MVD is never requested. |
| New 3DS, New 3DS XL, New 2DS XL | Same features plus conditional C-stick, ZL/ZR, and a hardware AVC trial | Confirm MVD service access, RGB565 colors, orientation and fallback. Repeat under both launch formats. |
| Keyboard and UI | UTF-8 with the shared system font and regional system keyboard | Check glyph coverage, English/Japanese, wake, HOME and reconnection. |
| Lid | Binary PTM data on folding models, separate APT sleep / wake reports | Check real contact, sleep switch on original 2DS, and notification delivery before Wi-Fi stops. |
| Audio | PCM16LE mono at 24 kHz, two packets to prime, bounded NDSP ring | Test silence, gaps, mute, latency and device changes. |
| Files | SHA-256, one active transfer, 8 KiB chunks | Check free-space reporting, low space, same-name rejection, cancellation and retry on SD. |

For AVC the client uses linear memory and normalizes Annex B start codes for libctru. It advertises MVD only if the hardware service rendered the local 400×240 trial and two sample pixels differ. The stream requires independent baseline IDRs. A failed picture requests a fresh JPEG negotiation. JPEG remains available on Old devices. The hardware paths and end-to-end latency remain unmeasured.
