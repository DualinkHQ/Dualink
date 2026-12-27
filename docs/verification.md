# Verification / 検証記録

Alpha software. No physical console connected for these results. All hardware rows remain unverified. No claim of end-to-end latency or of compatibility with all titles.

| Function | Implementation and test | Limits |
| --- | --- | --- |
| TLS session | Windows 11, MSVC 19.51, Qt 6.8.3. CTest authenticated-session runs two endpoints over TCP loopback with TLS 1.2, authenticates, rejects an invalid PSK and pre-approval transfer, reconnects five times, revokes | One saved console. No Wi-Fi throughput result |
| Files | Bidirectional data match, digest mismatch, cancellation/retry, path rejection and overwrite refusal in session tests | Dedicated subfolder, 100 names, 256 MiB, 1 transfer. Real SD and full-volume test pending |
| PC remote | 400×240 JPEG decode on test endpoint. H.264 encoder emits SPS/PPS and IDR. Native screen/window sources, system audio and input paths in platform code | MVD, speaker output, keyboard regions and lid recovery need hardware |
| Game viewer | NTR-HR 0.3.9.0, viewer format reference 0.3.9.1, Luma 13.5. Synthetic JPEG, reliable and delta paths and audio packets tested separately. MJPEG AVI opened with another decoder | No upstream hardware interoperability confirmed. No raw/lossless support. CSND capture depends on title/runtime |
| Controls | Controller state, mappings, profiles, gyro, action IDs, release timer and opt-in target restriction | Driver, hotplug, game and IME behavior require target-specific tests. Luma cannot acknowledge release |
| Console | devkitARM C++17. New and Old code paths, 3DSX and CIA packaging | No install or on-device test |
| Desktop OS | Windows x64 primary. Other targets use separate CI builds | macOS and Linux interactive operation unverified. Linux key file is protected by user file permissions. No virtual pad on macOS |

## Recheck on hardware

1. Record model, runtime, title, LAN and versions. Start 3DSX, pair and reconnect. Confirm revocation blocks the saved key.
2. Start with JPEG. Check scaling, touch drag, scroll, keyboard, physical keys, panel, motion and sound. On New test the H.264 probe and forced JPEG fallback. Close the lid, use HOME and reconnect.
3. Transfer a temporary file each way, compare hashes and cancel a transfer. Confirm existing files are retained.
4. Exit the client. Use a compatible native title with NTR-HR and test each offered format separately. Check both screens, missing packets, audio source, touch in every layout, hotplug, losing focus and Luma release. Save and play a short recording. Record FPS for each screen separately.
