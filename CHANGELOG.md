# Changes

## 0.0.1 (unreleased)

In the Direct build, Game viewer now shows the console IP, Return to HOME and Back to Dualink. It no longer attempts a PC remote connection when leaving for HOME.

Standard Play on PC now loads the bundled NTR-HR 3.6 HR payloads with a BootNTR-derived loader instead of switching to BootNTR Selector. Dualink writes the patched payloads to `sdmc:/3ds/Dualink/ntr/`, loads NTR-HR and exits to HOME, where the game can be started. Loading requires Luma3DS v13 or newer with the 3GX loader. The selector installer, its local packaging option and its settings preference code were removed; Direct stays viewer-only and links neither the loader nor the payloads. Hardware loading is still untested.

The handheld application now uses GPL-2.0-only. The desktop and shared protocol retain MIT. The optional Direct test build opens the PC viewer for an existing game stream and omits the loader, title management access and installer.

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
