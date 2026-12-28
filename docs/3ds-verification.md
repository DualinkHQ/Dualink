# Handheld verification · 0.0.1

## Results

The user reported 60 fps and game audio on a New 3DS LL after starting 3.6 HR. This report covers the existing stream. It does not establish a cold start by Dualink or a rate in the other direction.

The single handheld build combines **Play on PC** (the NTR-HR loader) and the local **Game viewer** guide. Package checks cover the embedded loader data, `ptm:sysm` service, loader system calls and viewer guide strings; the former Direct viewer-only build is no longer produced. The build requests neither `am:u`, `am:net` nor `am:sys`. The guide test covers local exit, cancellation and re-entry without a PC. NTR-HR loading and its system patches have not been tested on hardware.

| Check | Environment | Result |
| --- | --- | --- |
| Cross-compile | WSL Ubuntu 24.04, devkitPro/devkitarm 20260610 (amd64), devkitARM r68 GCC 16.1.0, C++17 | libctru 2.7.0, citro2d 1.7.0, citro3d 1.7.1 and libjpeg-turbo 3.1.3 linked. Pinned Mbed TLS 3.6.8 built from source with the handheld EC J-PAKE and saved-key PSK configuration. |
| Container checks | 3dsxtool, 3dsxdump, makerom 0.19.0, ctrtool 1.3.0 | ARM entry point 0x00100000. 3DSX had embedded title and custom icon. CIA had the same three load segments after decompression, original icon and silent banner, SD access and provisional title ID 000400000FD41B00. No official signature. |
| HOME launch screen | makerom and ctrtool | The previous CIA lacked a launch logo. The new verifier rejected it. The replacement CIA has the pinned 8192-byte homebrew logo and a matching NCCH hash. Hardware verification of the reported SD removal error is pending. |
| Native boundary tests | GNU C++17, ASan and UBSan | Header golden vectors including the zero-length game request, invalid PIN, filename restrictions, malformed UTF-8 and synthetic AVC SPS/IDR sample passed. No decoder runs in this check. |
| Independent TLS peer | Linux TCP loopback, Mbed TLS client against OpenSSL 3.5.10 via Python 3.13.18 | Incorrect saved key rejection, persistent key reconnect, five interrupted handshakes, segmented header, ping response, input bytes, out-of-order sequence rejection and Release → Game → Bye passed. This OpenSSL fixture exercises the saved-key connection only. |
| File I/O | Client storage implementation and temporary host directory | 16,401 random bytes and a Japanese filename round-tripped. Rejected oversized and unsafe names, truncated transfers, digest mismatch and overwrite. Cancellation, retry and cleanup passed. |
| NTR-HR payload relocation | Production `payload_patch.cpp`, GNU C++17, ASan and UBSan on Linux | All seven bundled 3.6 HR payloads checked for exact input sizes, deterministic output, 0x900-byte trailer, slot bounds and file round trip. Verified BootNTR's no-xref result for `/axiwram.dmp` in the boot payload, dump relocation with a synthetic xref, binary/plugin/debug slot packing on New and Old 3DS, invalid payloads and overlong paths. This is not a loader or hardware test. |
| CIA access | ctrtool and exheader inspection | The CIA declares the eleven added system calls and `ptm:sysm`; it embeds all seven payloads, the NTR loader data and the local viewer guide strings (`Return to HOME`, `Back to Dualink`). Build and package verification pass. |
| Viewer guide | C++ state logic (`tools/check.cpp`) | Checked local exit, cancellation and re-entry without a PC. The package check rejects the former PC viewer request string. No physical console input test. |
| Physical 3DS family | No console used by the automated tests | Hardware launch, NTR-HR payload loading, service and kernel patches, in-game streaming, audio, Game viewer and restart behavior require separate checks. |
| Shell sync | C++ state logic and TLS loopback | Tested open/close inversion, duplicate suppression, original 2DS, unknown models and APT state fallback. Checked wire values 0–3, invalid value rejection and release during teardown. No physical hinge or sleep delivery test. |

The host test compiles the production `link.cpp` and `storage.cpp` with Linux adapters for the clock, entropy, thread and lock calls. It enables loopback only in this test build. The test peer implements its own big-endian framing in Python, using an independently generated temporary key. It does not assess console entropy, performance, Wi-Fi, FAT quirks or the PC application's behavior.

The Linux payload test compiles `source/ntr/payload_patch.cpp` against the bundled payload files and a temporary output folder. It does not exercise the BootNTR loader, SVC wrappers or NTR-HR runtime. The C and assembly loader files under `source/ntr/` and `source/ntr_launch.cpp` are only cross-compiled. The console build links the loader's custom SVC wrappers from `source/ntr/csvc.s`. The CIA check verifies neither `am:u`, `am:net` nor `am:sys` is requested, and `ptm:sysm`, the loader system calls, payload data and viewer guide strings are present. No BootNTR Selector installer is bundled and no separate Direct build is produced.

## Reproduction

Run from `apps/3ds` using the [listed tools](../apps/3ds/README.md).

```sh
make -j2 verify
bash tools/host-test.sh
(cd build && sha256sum -c SHA256SUMS)
```

Locally, the official SDK layers were checked against their SHA-256 digests and unpacked in an isolated user cache because Docker Desktop was unavailable. CI runs the corresponding pinned container. Makerom creates varying ticket metadata, so verify a download against the published release sums.

## Hardware handoff

1. Record the exact console, launch method, homebrew environment, host OS, AP band and signal strength. If the CIA ID is already installed by another app, use 3DSX. A check against published Universal-DB metadata found no matching ID, but many entries omit it.
2. With PC permissions off, pair over a private LAN, disconnect and reconnect. Confirm a revoked key cannot resume. Test the letter keys, Japanese input if supported, long press, drag, scroll and release against a blank text editor. Check both language settings.
3. On Old, confirm no MVD or extra controls. On New, check extra controls, test the 400×240 probe, hardware colors, screen orientation and fallback after a decode failure. Verify NDSP initialization with and without the user's own DSP component. Measure audio gaps and drift.
4. Repeat through HOME, lid, network loss, cancellation and SD free-space failure. Verify responsive input and release during transfers. Do not infer one-way latency from ping times.
5. With desktop lid sync enabled, check the initial state, closure, wake and reconnect on a hinged model. Confirm the flat 2DS reports only sleep/wake. Check HOME and Wi-Fi loss separately. Compare physical observations to the desktop state and record any missed packets.
6. Confirm the opening screen offers Control PC, Play on PC and Game viewer. Open Play on PC both offline and from Settings during a session on a console with Luma3DS v13+ and the 3GX loader. Confirm progress is shown, seven files appear under `sdmc:/3ds/Dualink/ntr/` with the sizes in [source/ntr/README.md](../apps/3ds/source/ntr/README.md), and the viewer switches only for an active connection. Confirm Dualink exits to HOME, then start a game and check the stream and audio. Repeat with NTR-HR already running and with the game closed and reopened. On Old models, confirm the regular 3.6 HR mode starts and streams. Check the error paths for a missing 3GX loader, unsupported firmware, SD write failure and insufficient memory. Force a failure after service patching to verify the restart prompt and that the console restarts cleanly. Record whether the 3DSX host can load NTR-HR.
7. Open Game viewer offline, while connected, and with an unreachable saved PC. Confirm the console IP, Return to HOME without reconnecting or requesting a viewer, Back/B to Dualink, and re-entry after cancelling.
