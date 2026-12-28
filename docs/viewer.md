# Play on PC

## Connect

1. Use the same trusted LAN on the PC and 3DS. In Dualink on the 3DS, choose **Play on PC**. Dualink loads the bundled NTR-HR 3.6 HR and returns to HOME. Luma3DS v13 or newer with the 3GX loader is required.
2. Launch a native 3DS game from the HOME Menu.
3. Choose **Play on PC** on the computer. If Dualink needs the console's IP address, enter it here and press Enter. You can also edit it under **Settings → Stream** and press **Apply** or Enter.
4. To control the game, enable InputRedirection in Rosalina on the 3DS and press F8 on the PC after video appears.

Switching from PC sharing or standby asks for confirmation. Navigating between pages keeps the stream running. Choose **Disconnect** to stop receiving. Dropped packets can prevent a release report from reaching the console. If a button remains pressed, disable the input service on the 3DS.

If no video arrives, confirm NTR is running, check the IP address and use **PC network** to choose the same LAN as the 3DS. Retry from the same screen. The defaults under **Settings → Stream → Advanced settings** are JPEG Compat, UDP 8001 and stream requests on TCP 8000. The NTR and Luma protocols do not authenticate or encrypt this traffic. Never forward their ports to the internet.

## Picture quality

Choose a preset under **Settings → Stream** while watching. If stream requests are enabled, Dualink sends these values through the existing connection. The runtime and title determine the actual output.

| Preset | Requested JPEG quality | Bandwidth limit |
| --- | --- | --- |
| Sharp | 93 | 18 Mib/s |
| Balanced | 82 | 12 Mib/s |
| Low bandwidth | 58 | 6 Mib/s |

Choose Sharp for fine text and edges. Try Low bandwidth if video stalls. Automatic adjustment uses the chosen quality as its upper bound. Stream format and audio source changes take effect on reconnect. **Settings → Picture & sound** controls scaling. The default filter uses linear interpolation.

## Formats and limits

| Transport | Implementation | Verification |
| --- | --- | --- |
| NTR JPEG Compat | Independent 8-bit frame IDs per panel, 1444-byte chunks plus a four-byte header, end flag, four pending frames per panel, bounded duplicate and reorder handling, 125 ms expiry | Local UDP demo through actual JPEG decode and Qt scene graph. Synthetic missing, duplicate, delayed and reordered fragments tested. |
| NTR-HR JPEG RS | 12-bit packet IDs, two assembly lanes, one to three scan segments, ordered feedback and missing ranges, session reset, restart interval reconstruction | Synthetic data. Retransmissions recover missing originals. FEC repair symbols are ignored. |
| NTR-HR JPEG RS Delta | Ranked canonical codes, differential coefficients, per-display and per-field references, inverse DCT, reference reset after malformed data or persistent loss | Generated constant-luma and changed-luma frames, out-of-order arrival, gap expiry and reset. No physical Delta stream confirmed. |
| NTR-HR audio | Plain and v2 in-band stereo PCM, 32,728 Hz, 160 sample pairs per block. Sequence checks, silence insertion, bounded queue, startup buffering and resampling | Synthetic plain and in-band audio, quiet, signal, loss and re-prime. The receiver cannot infer the capture hardware from a mixed PCM packet. |
| Luma InputRedirection | Independent UDP 4950 transmission using 12-byte or 20-byte reports. System buttons are never sent. | Byte fixtures, remapped inputs, scaled touch and loopback UDP. Console delivery and real controllers unverified. |
| Uncompressed and lossless | Not implemented. These formats require additional reconstruction and bandwidth. | No claim of full HR coverage. |

Compatibility targets are NTR-HR **v0.3.9.0** and Luma3DS **v13.5**. The New-model CSND capture path remains experimental in the external runtime. DSP and CSND availability depends on the title and setup. Old-model game streaming, downsample and wide-image variants have not been hardware-tested. A requested quality, priority, wide mode or bandwidth cap can be ignored by a runtime. A compatibility fallback is reported by the received format. DS, DSiWare and GBA modes are outside this path.

## Input and windows

Choose **3D device** in the layout list to see the stream on a console model. **3D setup** opens the model and appearance controls. The visual model is separate from the connected console's reported capabilities. Only a confirmed New model sends C-stick and ZL/ZR inputs.

For a real stream, enable Luma InputRedirection on your console and press **F8** in the active viewer. The keyboard, connected pad, on-screen buttons and lower touchscreen are combined. Click and hold a model button to hold that control. Drag on the lower display to send a touch path. In the main window or full screen, drag empty space or use the right button to rotate. Scroll to zoom. Double-click empty space to reset the view. Switching windows, losing focus and changing modes disarm input. Press F8 again in the desired window.

In all five flat layouts, choose **Screens only** to hide the main UI. This preserves the selected layout, swap setting and filter, and remembers each layout’s width. Right-drag to move, scroll to resize, then press Esc or F11, right-click or use Return to restore the main viewer.

Choose **Device only** while viewing the 3D model to hide the main window and keep just the console in a transparent frameless window. The desktop compositor must support window transparency. The full model fits inside the window. The wheel resizes the entire window around the pointer, within the current monitor’s usable area.

| Action in Device only | Control |
| --- | --- |
| Move | Right drag, middle drag, or Alt+left drag |
| Rotate | Left drag on the shell |
| Resize the window | Wheel or Ctrl+wheel |
| Enable or disable input | F8, with the real stream active |
| Return to Dualink and release input | Return, Escape, F11, right-click without dragging, or close the window |

**Settings → Controls** lets you set a keyboard key and gamepad source for each 3DS button or stick direction. The gamepad labels use the Xbox-style layout, with arrows indicating physical position. LS/RS are the left/right sticks. Assigning an in-use source swaps its destination. Select the dash to unbind it. Changes take effect immediately and persist across restarts. The ABXY presets select positions or labels. Reset all restores these defaults.

| PC control | 3DS |
| --- | --- |
| Arrow keys | D-pad |
| X, Z, S, A | A, B, X, Y |
| Enter, Backspace | Start, Select |
| Q, E | L, R |
| I, J, K, L | Circle Pad |
| T, F, G, H and 1, 3 | New-model C-stick and ZL, ZR |

Gamepads use XInput on Windows, the Xbox-style joydev layout at `/dev/input/js0` on Linux and Game Controller extended profiles on macOS. Face-button labels can replace position-based mapping. Re-enable input after a controller is unplugged. Monitor the input button separately from video status.

Use **••• → Split windows** to open two clean OBS window-capture sources. Drag a window with the left mouse button while input is off, resize from its lower right corner, and right-click or press Escape to close. F11 opens the current arrangement full-screen. In full-screen and Device only, press Esc or F11 to return, or move the mouse to reveal the Return button at the top right. F8 toggles input in a detached window. The Vivid option uses a GPU color filter. No filter changes game rendering resolution.

## Sound and files

Open **Sound** in the viewer to check playback and the audio source. For wireless sound, load NTR-HR 3.6 HR from **Play on PC** in Dualink and check **Audio Capture** in the NTR-HR menu (X + Y). Availability depends on the game. If changing sources during a session, stop any recording and choose **Reconnect with this source**.

The default audio selection requests the stream's PCM. A line input must be explicitly selected in Settings before reconnecting. The device must support stereo signed 16-bit PCM at 48 kHz. Monitoring and its volume affect speakers only. Select audio off to record without sound. If the selected input is missing, the viewer does not automatically switch microphones. Video can continue when audio is unavailable.

Open **•••** to save a snapshot or start recording. Choose a destination under **Settings → Picture & sound → Save to**. Snapshots are PNG. Recordings are AVI with MJPEG video at 400 × 480 and 30 samples per second of the two-screen display, plus stereo PCM at 48 kHz. Recording uses a dedicated thread and samples the latest image. It can repeat or skip game frames. Duration is limited to one hour, approximately 1.9 GB, or low disk space, whichever comes first. A write failure can leave a partial file. The capture always includes both panels at standard size. The DEMO watermark is part of the test image and remains in captures.

## Tests and measurements

```powershell
cmake -S libs/viewer -B .work/viewer/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build .work/viewer/build --target viewer_tests dualink_viewer_qmllint
ctest --test-dir .work/viewer/build -V
```

Use a Qt 6.8.3 development environment with Quick, Controls, Network, Multimedia and Test. On Windows use the x64 MSVC developer shell. To inspect native rendering, set `DUALINK_VIEWER_TEST_OUTPUT` to an empty existing directory and run the test executable directly. This creates PNG screenshots and a one-second AVI with silence followed by a generated test signal. Running `ffmpeg -v error -xerror -i signal.avi -f null -` with an independently installed FFmpeg decoded that AVI without errors. No external executable is required at runtime.

One short Windows 11 x64 release-build sample used self-generated JPEG Q90, 400 × 240 and 320 × 240, loopback UDP, audio disabled, no physical console. A one-second receiver interval during the native demo test reported 30 top and 30 bottom frames/s and 13.30 Mb/s of UDP payload. Mean fragment assembly was 0.28 ms and decode plus rotation 1.42 ms. These measurements are illustrative and can vary between runs. Texture setup measures CPU time submitting a Qt texture and node, not GPU completion. The RS queue counter shows packets waiting for gaps. No network RTT or end-to-end latency is inferred.

## Hardware checklist

Record model, firmware, runtime version, title, LAN conditions and chosen settings for each test. Check both displays, rapid changes, orientation, touch corners and mixed DPI, frame loss, reconnection, input release, speaker output and recorded sync. Repeat with each advertised mode individually. Measure each display separately and record any fallback. A user has confirmed receiving game video from a physical 3DS. This report does not identify the active format, measure frame rate or confirm other combinations. Input, audio and per-model verification remain pending.
