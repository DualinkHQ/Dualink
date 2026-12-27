# Game viewer

## Connect a console

1. Connect the PC and 3DS to a trusted private LAN. In **Connections**, set the console's IPv4 address, this PC's receiving interface and the model. Leave the model unknown if unsure. Only a confirmed New model sends C-stick and ZL/ZR.
2. Close the Dualink homebrew app on the 3DS. Start your already-installed compatible capture environment and a native 3DS title. No console software or drivers are installed by the desktop viewer.
3. In **Game viewer → Settings** choose JPEG Compat first. Keep UDP 8001 unless a compatible runtime supports a different destination. Select **Connect**. With the request option enabled the viewer sends the stream request and heartbeats to TCP 8000. With that option off it listens only. Allow the selected port on a private firewall profile if needed.
4. If using the separate input service, enable InputRedirection in Rosalina on the console. Once video is available choose **Enable input**. Click or drag within the lower image to send touch. Press Escape, leave the viewer, or disconnect to release. Delivery to the external service is unconfirmed even when a local send succeeds.
5. Use **Disconnect** before changing the active capture setup. If streaming continues on the console, stop it there.

NTR and Luma use unencrypted, unauthenticated LAN traffic. Only a user-specified IPv4 peer and an explicitly selected private interface are used. Do not expose these ports to the internet. The viewer does not discover NTR consoles. A network outage can prevent release messages reaching the console. Stop the input service on the console if a control remains held.

## Formats and limits

| Transport | Implementation | Verification |
| --- | --- | --- |
| NTR JPEG Compat | Independent 8-bit frame IDs per panel, 1444-byte chunks plus a four-byte header, end flag, four pending frames per panel, bounded duplicate and reorder handling, 125 ms expiry | Local UDP demo through actual JPEG decode and Qt scene graph. Synthetic missing, duplicate, delayed and reordered fragments tested. |
| NTR-HR JPEG RS | 12-bit packet IDs, two assembly lanes, one to three scan segments, ordered feedback and missing ranges, session reset, restart interval reconstruction | Synthetic data. Retransmissions recover missing originals. FEC repair symbols are ignored. |
| NTR-HR JPEG RS Delta | Ranked canonical codes, differential coefficients, per-display and per-field references, inverse DCT, reference reset after malformed data or persistent loss | Generated constant-luma and changed-luma frames, out-of-order arrival, gap expiry and reset. No hardware stream captured. |
| NTR-HR audio | Plain and v2 in-band stereo PCM, 32,728 Hz, 160 sample pairs per block. Sequence checks, silence insertion, bounded queue, startup buffering and resampling | Synthetic plain and in-band audio, quiet, signal, loss and re-prime. The receiver cannot infer the capture hardware from a mixed PCM packet. |
| Luma InputRedirection | Independent UDP 4950 transmission using 12-byte or 20-byte reports. System buttons are never sent. | Byte fixtures, remapped inputs, scaled touch and loopback UDP. Console delivery and real controllers unverified. |
| Uncompressed and lossless | Not implemented. These formats require additional reconstruction and bandwidth. | No claim of full HR coverage. |

Compatibility targets are NTR-HR **v0.3.9.0** and Luma3DS **v13.5**. The New-model CSND capture path remains experimental in the external runtime. DSP and CSND availability depends on the title and setup. Old-model game streaming, downsample and wide-image variants have not been hardware-tested. A requested quality, priority, wide mode or bandwidth cap can be ignored by a runtime. A compatibility fallback is reported by the received format. DS, DSiWare and GBA modes are outside this path.

## Input and windows

Choose **3D device** in the layout list to see the stream on a console model. **3D setup** opens the model and appearance controls. The visual model is separate from the connected console's reported capabilities. The New-model setting in Connections controls which input fields may be sent. The demo always stays local.

For a real stream, enable Luma InputRedirection on your console and press **F8** in the active viewer. The keyboard, connected pad, on-screen buttons and lower touchscreen are combined. Click and hold a model button to hold that control. Drag on the lower display to send a touch path. Drag empty space or drag with the right button to orbit, scroll to zoom and double-click empty space to reset the view. Switching windows, losing focus and changing modes disarm input. Press F8 again in the desired window.

Choose **Device only** while viewing the 3D model to hide the main window and keep just the console in a transparent frameless window. The desktop compositor must support window transparency.

| Action in Device only | Control |
| --- | --- |
| Move | Alt+left drag, or middle-button drag |
| Resize the window | Ctrl+wheel, or drag an edge |
| Enable or disable input | F8, with the real stream active |
| Return to Dualink and release input | Escape, right-click without dragging, or close the window |

**Settings → Input mapping** lets you set a keyboard key and gamepad source for each 3DS button or stick direction. The gamepad labels use the Xbox-style layout, with arrows indicating physical position. LS/RS are the left/right sticks. Assigning an in-use source swaps its destination. Select the dash to unbind it. Changes take effect immediately and persist across restarts. The ABXY presets select positions or labels. Reset all restores these defaults.

| PC control | 3DS |
| --- | --- |
| Arrow keys | D-pad |
| X, Z, S, A | A, B, X, Y |
| Enter, Backspace | Start, Select |
| Q, E | L, R |
| I, J, K, L | Circle Pad |
| T, F, G, H and 1, 3 | New-model C-stick and ZL, ZR |

Gamepads use XInput on Windows, the Xbox-style joydev layout at `/dev/input/js0` on Linux and Game Controller extended profiles on macOS. Face-button labels can replace position-based mapping. Re-enable input after a controller is unplugged. Monitor the input button separately from video status.

Use **Split** to open two clean OBS window-capture sources. Drag a window with the left mouse button while input is off, resize from its lower right corner, and right-click or press Escape to close. F11 opens the current arrangement full-screen. F8 toggles input in a detached window. The Vivid option uses a GPU color filter. No filter changes game rendering resolution.

## Sound and files

The default audio selection requests the stream's PCM. A line input must be explicitly selected in Settings before reconnecting. The device must support stereo signed 16-bit PCM at 48 kHz. Monitoring and its volume affect speakers only. Select audio off to record without sound. If the selected input is missing, the viewer does not automatically switch microphones. Video can continue when audio is unavailable.

Choose a destination under **Settings → Save to**. Snapshots are PNG. Recordings are AVI with MJPEG video at 400 × 480 and 30 samples per second of the two-screen display, plus stereo PCM at 48 kHz. Recording uses a dedicated thread and samples the latest image. It can repeat or skip game frames. Duration is limited to one hour, approximately 1.9 GB, or low disk space, whichever comes first. A write failure can leave a partial file. The capture always includes both panels at standard size. The DEMO watermark is part of the test image and remains in captures.

## Tests and measurements

```powershell
cmake -S libs/viewer -B .work/viewer/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build .work/viewer/build --target viewer_tests dualink_viewer_qmllint
ctest --test-dir .work/viewer/build -V
```

Use a Qt 6.8.3 development environment with Quick, Controls, Network, Multimedia and Test. On Windows use the x64 MSVC developer shell. To inspect native rendering, set `DUALINK_VIEWER_TEST_OUTPUT` to an empty existing directory and run the test executable directly. This creates PNG screenshots and a one-second AVI with silence followed by a generated test signal. Running `ffmpeg -v error -xerror -i signal.avi -f null -` with an independently installed FFmpeg decoded that AVI without errors. No external executable is required at runtime.

One short Windows 11 x64 release-build sample used self-generated JPEG Q90, 400 × 240 and 320 × 240, loopback UDP, audio disabled, no physical console. A one-second receiver interval during the native demo test reported 30 top and 30 bottom frames/s and 13.30 Mb/s of UDP payload. Mean fragment assembly was 0.28 ms and decode plus rotation 1.42 ms. These measurements are illustrative and can vary between runs. Texture setup measures CPU time submitting a Qt texture and node, not GPU completion. The RS queue counter shows packets waiting for gaps. No network RTT or end-to-end latency is inferred.

## Hardware checklist

Record model, firmware, runtime version, title, LAN conditions and chosen settings for each test. Check both displays, rapid changes, orientation, touch corners and mixed DPI, frame loss, reconnection, input release, speaker output and recorded sync. Repeat with each advertised mode individually. Measure each display separately and record any fallback. Hardware verification remains pending.
