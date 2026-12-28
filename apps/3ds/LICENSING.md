# Dualink for Nintendo 3DS

Copyright (c) 2026 Dualink contributors

The Dualink handheld program, its original source, build scripts, tests and original assets in this directory are licensed under the GNU General Public License, version 2 only (SPDX `GPL-2.0-only`). You may redistribute and modify the program under those terms. It is distributed without warranty, including without any implied warranty of merchantability or fitness for a particular purpose. See [the full license](LICENSE).

The handheld code was changed on 2026-12-28 to add an independent viewer handoff build, embed the NTR-HR 3.6 HR runtime and its BootNTR-derived loader, and distribute the handheld under GPLv2. Earlier MIT grants remain valid. The existing MIT notice for inherited code is preserved in the [repository license](../../LICENSE), also supplied with source packages. The PC application and common protocol sources in `libs/protocol` retain the MIT license.

See [component notices](third_party/NOTICE.md) for third-party terms and [source/ntr/README.md](source/ntr/README.md) for the exact NTR-HR payloads, their hashes and upstream sources. The handheld uses Mbed TLS 3.6.8 under its GPL-2.0-or-later option, selecting version 2. This choice is specific to the handheld. The original Mbed TLS archive and the handheld's configuration header are supplied with the source package.

For a rebuild, use the source tree and matching dependency versions in [the build instructions](README.md) and [the handheld workflow](../../.github/workflows/handheld.yml). The normal output is in `build/` and the Direct output is in `build/direct/`. The normal output embeds the NTR-HR 3.6 HR runtime payloads and the BootNTR loader; the Direct output contains neither, nor the selector installer.
