# Changes

## 0.0.9

- Dualink shows your 3DS IP address on the upper screen. Use it to connect from the desktop app.

## 0.0.8

- Choose **Français** in the Windows installer, the desktop app or the 3DS app.
- On first launch, Dualink uses the language you chose during Windows setup. Updating keeps your saved language.
- Fixed a crash that could occur when the 3DS checked for button presses.

## 0.0.7

- Changing the 3D model keeps mirroring and recording active. Long AVI recordings report the correct audio duration.
- Sound settings show the active recording source while you choose a different input. You can connect a USB input while Dualink is open.
- PC remote keeps your selected display or window when monitors change. If the source disappears, sharing pauses until you choose another one.
- File transfers handle slow connections and cancellations. Changing a shared folder refreshes the file list on the 3DS.
- The 3DS can recover pairing settings after an interrupted save. Returning to the pad with B no longer sends Esc to the PC.

## 0.0.6

- Device only keeps the whole 3DS in view while you rotate it. Drag the window across monitors with the right mouse button.
- The Windows viewer reopens the audio output if playback stalls or the default device changes. The video connection stays open.
- The home screen and viewer use a softer moving background. Switches slide between states.
- The Controls tab explains how to use F8 to control a game from the PC.

## 0.0.5

- Select Dualink on the 3DS HOME Menu to see a 3D handheld with the Dualink logo. The icon now fills all four corners in both the CIA and 3DSX builds.
- Windows setup opens in English on first launch. Existing installations keep their saved language.

## 0.0.4

- Refreshed Windows, installer and handheld screens, with a new SVG app icon and five display languages.
- Added Windows and 3DS updates from GitHub Releases, including in-app CIA updates, PC time sync and manual update clock settings.
- Added Windows setup preferences, system tray controls and remote view controls for multiple displays.
- Updated the game viewer, including stable 3D model sizing during rotation and a moving background.

## Earlier development builds

The Direct build and its Game viewer guide were removed. The single Dualink handheld app offers Control PC and Play on PC. Play on PC loads the bundled NTR-HR 3.6 HR payloads with the BootNTR-derived loader, writes them to `sdmc:/3ds/Dualink/ntr/` and exits to HOME, where the game can be started. Loading requires Luma3DS v13 or newer with the 3GX loader. The Direct build option, packaging flag and viewer-only edition were removed. Hardware loading is still untested.

The handheld application now uses GPL-2.0-only. The desktop and shared protocol retain MIT. The handheld embeds the NTR-HR 3.6 HR runtime payloads and its BootNTR-derived loader; it no longer requests AM title management access or includes a selector installer.

Fixed white patches at the rounded corners of the Windows main window. The window outline follows resizing and display scaling, and expands to a rectangle when maximized or full screen.

On New 3DS models, Play on PC now selects 3.6 HR in a compatible BootNTR Selector setup. The first change backs up the original preference. First-time setup and unrecognized files use the selector's own menu.

Added a frameless Screens only view for all five flat layouts. Game audio now keeps its selection when the device list changes and starts playback on Windows outputs using a different mix format. PC remote reports sound activity and output errors.

PC remote now targets up to 60 fps in low latency mode. The PC adapts compression to decode feedback and releases stale frames when the console skips ahead. Sent fps, acknowledged fps and frame round trip are visible while sharing.

Added an optional local packaging step for one-time game streaming setup with a verified, user-supplied BootNTR Selector. Standard builds exclude it.

Added a homebrew launch logo to the CIA and check its exact contents during packaging. The previous build had an empty launch logo region.

Put mappings beside the controller and compacted both pages of the action panel. Added file sizes, filtering, drop targets, explicit progress, automatic list refresh and in-session folder changes.

Rounded the desktop window and input controls, replaced platform file and color dialogs, added Lucide SVG icons, animated navigation and clarified the session indicator. The handheld models now have separate lid and base dimensions and aligned hinge pivots.

Home now offers Play on PC and Control PC. The viewer remembers paired addresses and lets users edit them directly. The handheld can switch to a compatible installed BootNTR Selector. Device-only mode supports right-drag movement and wheel resizing. Esc and F11 restore the app.

Added six physical console layouts with editable finishes and an optional lid state report. Added projected touch input, a transparent standalone window, direct controller picking and editable PC bindings.

Initial experimental desktop and handheld builds. Includes a Qt game viewer, TLS-paired PC remote, controller profiles, panel actions and folder transfer. See docs/verification.md for the boundaries of the test results.
