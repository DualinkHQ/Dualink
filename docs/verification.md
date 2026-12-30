# Verification / 検証記録

On a New 3DS LL the user reported a 60 fps reading and working game audio on the PC after starting 3.6 HR. This is a single report for the console-to-PC direction. Per-screen rates, sustained performance and end-to-end latency were not measured. NTR-HR loading and automatic viewer handoff still require physical testing. Results below are software tests.

| Function | Implementation and test | Limits |
| --- | --- | --- |
| TLS session | Windows 11, MSVC 19.51, Qt 6.8.3. CTest authenticated-session runs two endpoints over TCP loopback with TLS 1.2, authenticates, rejects an invalid PIN and pre-approval transfer, reconnects five times, revokes | One active console at a time. No Wi-Fi throughput result |
| Files | Bidirectional data match, digest mismatch, cancellation/retry, path rejection and overwrite refusal in session tests | Dedicated subfolder, 100 names, 256 MiB, 1 transfer. Real SD and full-volume test pending |
| PC remote | 400×240 JPEG decode on test endpoint. H.264 encoder emits SPS/PPS and IDR. Native screen/window sources, system audio and input paths in platform code | MVD, speaker output, keyboard regions and lid recovery need hardware |
| Game viewer | NTR-HR 0.3.9.0, viewer format reference 0.3.9.1, Luma 13.5. Synthetic JPEG, reliable and delta paths and audio packets tested separately. MJPEG AVI opened with another decoder | No complete title or format compatibility matrix. No raw/lossless support. CSND capture depends on title/runtime |
| Controls | Controller state, mappings, profiles, gyro, action IDs, release timer and opt-in target restriction | Driver, hotplug, game and IME behavior require target-specific tests. Luma cannot acknowledge release |
| Console layout | Six projected models, texture mapping, hit IDs, angle changes and the fixed 2DS tested. On Windows verified transparency, rotate, zoom, restore, simultaneous on-screen and keyboard input, drag and neutral via loopback | Styling estimated from photographs. PTMU reports binary lid state only. Real hardware, wireless delivery at sleep, physical gamepad and OS differences remain unconfirmed |
| Console | devkitARM C++17. New and Old code paths, 3DSX and CIA packaging | No install or on-device test |
| Desktop OS | Windows x64 primary. Other targets use separate CI builds | macOS and Linux interactive operation unverified. Linux key file is protected by user file permissions. No virtual pad on macOS |

## Desktop controls

The desktop uses the Lucide SVG set from lucide-static 1.96.0. See licenses/Lucide.txt. The SVG stroke color follows the current theme. Settings → Animations controls navigation and popup transitions.

Windows checks cover the corner alpha at normal and maximized sizes, hover and keyboard selection of LAN adapters, closing a folder picker with Escape, window controls and the two themes. The independent picker checks cover UTF-8 and special characters in local paths, file and folder selection, invalid paths, the color plane, brightness and hex input. The shell geometry check covers six models and seven views each. See [console dimensions](console.md) for the distinction between published measurements and visual estimates.

## Saved devices

Windows tests used two simulated consoles with the same model, IP and name. Verified separate credentials, color persistence, rejection of the other key, restart, switching and deletion. Also tested migration of a single saved console. No simultaneous streaming or pairing is assumed.

## Local integration evidence

* Windows 11 x64, MSVC 19.51, Ninja 1.13.2, CMake 4.4.2 and the Qt 6.8.3 MSVC x64 SDK. Run `./scripts/check.ps1` after building. See [viewer results](viewer.md) and [3DS results](3ds-verification.md) for the separate transports.
* Optional interactive check from the developer shell: `cmake --build --preset desktop --target native_probe`, then `./out/pc/native_probe.exe input screenFrames windowFrames loopback -o probe.txt,txt`. This raises a test window, moves the pointer, and only sends the test input after checking the foreground target. Leave it focused until the test exits. No screen or audio is stored.
* The native probe passed all six Qt Test phases. It captured a 3440×1440 desktop and followed green-to-red changes in a 522×328 test window with a 400×240 crop. SendInput produced A, Japanese あ, drag, button release and wheel events. WASAPI returned 32,640 bytes from silent loopback. This validates the PC side. It is not a speaker, HDMI, line-in or Wi-Fi test.
* With the desktop app open, `Dualink.exe --review review` uses isolated settings, local demo frames and anonymized source names. The native window saves seven English light and seven Japanese dark views including narrow and wide layouts. The viewer demo contains two visible DEMO labels.
* CI evidence: [desktop matrix](https://github.com/DualinkHQ/Dualink/actions/workflows/desktop.yml) and [handheld](https://github.com/DualinkHQ/Dualink/actions/workflows/handheld.yml). A CI build is not an interactive test on the target hardware.

## Recheck on hardware

1. Record model, runtime, title, LAN and versions. Start 3DSX, pair and reconnect. Confirm revocation blocks the saved key.
2. Start with JPEG. Check scaling, touch drag, scroll, keyboard, physical keys, panel, motion and sound. On New test the H.264 probe and forced JPEG fallback. Close the lid, use HOME and reconnect.
3. Transfer a temporary file each way, compare hashes and cancel a transfer. Confirm existing files are retained.
4. Exit the client. Use a compatible native title with NTR-HR and test each offered format separately. Check both screens, missing packets, audio source, touch in every layout, hotplug, losing focus and Luma release. Save and play a short recording. Record FPS for each screen separately.

## 3DS hardware test plan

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

CIA版と3DSX版で、接続・登録解除、タッチ、入力解除、スリープ、各言語の表示、音声、SDカード容量不足時の転送を確認します。「ゲームを映す」では、HOMEメニューからのゲーム起動と切り替え、映像・音声の受信と録画、起動失敗時の案内を確認します。
