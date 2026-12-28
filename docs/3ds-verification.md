# Handheld verification · 0.0.1

## Results

The user reported 60 fps and game audio on a New 3DS LL after starting 3.6 HR. This report covers the existing stream. It does not establish a cold start by Dualink or a rate in the other direction.

The Direct variant was cross-built with the selector object excluded. Package checks cover absence of AM user access, bundled RomFS installers and selector references. The simulated handoff covers an authenticated welcome, cancellation and disconnection. Hardware verification is pending.

| Check | Environment | Result |
| --- | --- | --- |
| Cross-compile | WSL Ubuntu 24.04, devkitPro/devkitarm 20260610 (amd64), devkitARM r68 GCC 16.1.0, C++17 | libctru 2.7.0, citro2d 1.7.0, citro3d 1.7.1 and libjpeg-turbo 3.1.3 linked. Pinned Mbed TLS 3.6.8 built from source with the handheld EC J-PAKE and saved-key PSK configuration. |
| Container checks | 3dsxtool, 3dsxdump, makerom 0.19.0, ctrtool 1.3.0 | ARM entry point 0x00100000. 3DSX had embedded title and custom icon. CIA had the same three load segments after decompression, original icon and silent banner, SD access and provisional title ID 000400000FD41B00. No official signature. |
| HOME launch screen | makerom and ctrtool | The previous CIA lacked a launch logo. The new verifier rejected it. The replacement CIA has the pinned 8192-byte homebrew logo and a matching NCCH hash. Hardware verification of the reported SD removal error is pending. |
| Native boundary tests | GNU C++17, ASan and UBSan | Header golden vectors including the zero-length game request, invalid PIN, filename restrictions, malformed UTF-8 and synthetic AVC SPS/IDR sample passed. No decoder runs in this check. |
| Independent TLS peer | Linux TCP loopback, Mbed TLS client against OpenSSL 3.5.10 via Python 3.13.18 | Incorrect saved key rejection, persistent key reconnect, five interrupted handshakes, segmented header, ping response, input bytes, out-of-order sequence rejection and Release → Game → Bye passed. This OpenSSL fixture exercises the saved-key connection only. |
| File I/O | Client storage implementation and temporary host directory | 16,401 random bytes and a Japanese filename round-tripped. Rejected oversized and unsafe names, truncated transfers, digest mismatch and overwrite. Cancellation, retry and cleanup passed. |
| Play on PC | Production selector state machine with test AM/APT calls on Linux | Checked unavailable loader, missing file, malformed package, mismatched product/version, pending and existing titles. With a locally supplied official regular v0.3.9.0 file, verified digest, explicit consent, a conflicting title appearing during confirmation, cancellation, short writes, finalization failure and import of exactly the verified bytes. |
| 3.6 HR preference | Temporary SD tree and simulated app switch | Checked the regular v0.3.9.0 settings identifier against the upstream package. Tested first run, incompatible settings, previous 3.6 selection, already-selected HR, backups, preservation of both paths and all dates, failed permission checks and the non-New path. Physical menu countdown and handoff remain unverified. |
| Physical 3DS family | No console used by the automated tests | Hardware launch, new app handoff, AM permissions, real installation and in-game behavior require separate checks. |
| Shell sync | C++ state logic and TLS loopback | Tested open/close inversion, duplicate suppression, original 2DS, unknown models and APT state fallback. Checked wire values 0–3, invalid value rejection and release during teardown. No physical hinge or sleep delivery test. |

The host test compiles the production `link.cpp` and `storage.cpp` with Linux adapters for the clock, entropy, thread and lock calls. It enables loopback only in this test build. The test peer implements its own big-endian framing in Python, using an independently generated temporary key. It does not assess console entropy, performance, Wi-Fi, FAT quirks or the PC application's behavior.

The Linux selector test compiles `selector.cpp` against a simulated title database and an in-memory import sink. It cannot install software or launch another application. The real console build links the [libctru application manager](https://github.com/devkitPro/libctru/blob/v2.7.0/libctru/include/3ds/services/am.h) and [APT title launcher](https://github.com/devkitPro/libctru/blob/v2.7.0/libctru/include/3ds/services/apt.h). The CIA check verifies that the application declares `am:u` and neither `am:net` nor `am:sys`. No installer or selector binary is bundled.

## Reproduction

Run from `apps/3ds` using the [listed tools](../apps/3ds/README.md).

```sh
make -j2 verify
bash tools/host-test.sh
(cd build && sha256sum -c SHA256SUMS)
```

The optional positive import test takes a local path after the host test build. Use `python3 tools/host/selector-test.py /path/to/BootNTRSelector-PabloMK7-Banner.cia` with the [regular v0.3.9.0 package](https://github.com/xzn/ntr-hr/releases/tag/v0.3.9.0). CI does not download that asset.

Locally, the official SDK layers were checked against their SHA-256 digests and unpacked in an isolated user cache because Docker Desktop was unavailable. CI runs the corresponding pinned container. Makerom creates varying ticket metadata, so verify a download against the published release sums.

## Hardware handoff

1. Record the exact console, launch method, homebrew environment, host OS, AP band and signal strength. If the CIA ID is already installed by another app, use 3DSX. A check against published Universal-DB metadata found no matching ID, but many entries omit it.
2. With PC permissions off, pair over a private LAN, disconnect and reconnect. Confirm a revoked key cannot resume. Test the letter keys, Japanese input if supported, long press, drag, scroll and release against a blank text editor. Check both language settings.
3. On Old, confirm no MVD or extra controls. On New, check extra controls, test the 400×240 probe, hardware colors, screen orientation and fallback after a decode failure. Verify NDSP initialization with and without the user's own DSP component. Measure audio gaps and drift.
4. Repeat through HOME, lid, network loss, cancellation and SD free-space failure. Verify responsive input and release during transfers. Do not infer one-way latency from ping times.
5. With desktop lid sync enabled, check the initial state, closure, wake and reconnect on a hinged model. Confirm the flat 2DS reports only sleep/wake. Check HOME and Wi-Fi loss separately. Compare physical observations to the desktop state and record any missed packets.
6. Open Play on PC both offline and from Settings during a session. Check that the matching selector opens and the viewer switches only for an active connection. If the loader retains APT ownership, verify the manual HOME guidance. On a separate system without the selector, inspect the first-install confirmation and cancel before making any changes. An actual install requires the owner's explicit on-device choice.
