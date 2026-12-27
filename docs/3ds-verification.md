# Handheld verification · 0.1.0-alpha.1

## Results

| Check | Environment | Result |
| --- | --- | --- |
| Cross-compile | WSL Ubuntu 24.04, devkitPro/devkitarm 20260610 (amd64), devkitARM r68 GCC 16.1.0, C++17 | Two separate staging directories built the application, libctru 2.7.0, citro2d 1.7.0, citro3d 1.7.1 and libjpeg-turbo 3.1.3 linked. Pinned Mbed TLS 3.6.8 built from source with the handheld PSK configuration. |
| Container checks | 3dsxtool, 3dsxdump, makerom 0.19.0, ctrtool 1.3.0 | ARM entry point 0x00100000. 3DSX had embedded title and custom icon. CIA had the same three load segments after decompression, original icon and silent banner, SD access and provisional title ID 000400000FD41B00. No official signature. |
| Native boundary tests | GNU C++17, ASan and UBSan | Header golden vector, invalid PSK input, filename restrictions, malformed UTF-8 and synthetic AVC SPS/IDR sample passed. No decoder runs in this check. |
| Independent TLS peer | Linux TCP loopback, Mbed TLS client against OpenSSL 3.5.10 via Python 3.13.18 | Initial PSK, incorrect key rejection, persistent key reconnect, segmented header, ping response, input bytes, out-of-order sequence rejection and clean release passed. |
| File I/O | Client storage implementation and temporary host directory | 16,401 random bytes and a Japanese filename round-tripped. Rejected oversized and unsafe names, truncated transfers, digest mismatch and overwrite. Cancellation, retry and cleanup passed. |
| Physical 3DS family | No device available | Unverified for both launch formats and for New and Old hardware. |
| Shell sync | C++ state logic and TLS loopback | Tested open/close inversion, duplicate suppression, original 2DS, unknown models and APT state fallback. Checked wire values 0–3, invalid value rejection and release during teardown. No physical hinge or sleep delivery test. |

The host test compiles the production `link.cpp` and `storage.cpp` with Linux adapters for the clock, entropy, thread and lock calls. It enables loopback only in this test build. The test peer implements its own big-endian framing in Python, using an independently generated temporary key. It does not assess console entropy, performance, Wi-Fi, FAT quirks or the PC application's behavior.

## Reproduction

Run from `apps/3ds` using the [listed tools](../apps/3ds/README.md).

```sh
make -j2 verify
bash tools/host-test.sh
(cd build && sha256sum -c SHA256SUMS)
```

Locally, the official SDK layers were checked against their SHA-256 digests and unpacked in an isolated user cache because Docker Desktop was unavailable. CI runs the corresponding pinned container. The two local 3DSX outputs were byte-identical. Makerom creates varying ticket metadata, so verify a download against the published release sums.

## Hardware handoff

1. Record the exact console, launch method, homebrew environment, host OS, AP band and signal strength. If the CIA ID is already installed by another app, use 3DSX. A check against published Universal-DB metadata found no matching ID, but many entries omit it.
2. With PC permissions off, pair over a private LAN, disconnect and reconnect. Confirm a revoked key cannot resume. Test the letter keys, Japanese input if supported, long press, drag, scroll and release against a blank text editor. Check both language settings.
3. On Old, confirm no MVD or extra controls. On New, check extra controls, test the 400×240 probe, hardware colors, screen orientation and fallback after a decode failure. Verify NDSP initialization with and without the user's own DSP component. Measure audio gaps and drift.
4. Repeat through HOME, lid, network loss, cancellation and SD free-space failure. Verify responsive input and release during transfers. Do not infer one-way latency from ping times.
5. With desktop lid sync enabled, check the initial state, closure, wake and reconnect on a hinged model. Confirm the flat 2DS reports only sleep/wake. Check HOME and Wi-Fi loss separately. Compare physical observations to the desktop state and record any missed packets.
