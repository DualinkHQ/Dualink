# Contributing

Original contributions to the desktop and shared protocol are MIT licensed. Original handheld contributions under `apps/3ds` use GPL-2.0-only. Retain all third-party licenses and follow the [handheld licensing notes](apps/3ds/LICENSING.md).

Open a pull request against `main`. Describe the behavior you changed and how you tested it. For desktop changes, run the build, CTest and QML lint. For changes to the wire format, update the golden vectors and both builds. Report the exact console model and runtime when hardware was tested, or identify the simulator. Use original patterns, no game content or proprietary system files.
