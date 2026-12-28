# Dualink desktop library notices

The MIT license in the project root covers Dualink’s original desktop and shared protocol code. This notice accompanies the optional third-party shared libraries in desktop packages. The exact plugin and translation set depends on the operating system. All these libraries retain their own copyrights and terms.

## Qt

This package uses **Qt 6.8.3**, copyright The Qt Company Ltd. and other contributors, under the **GNU Lesser General Public License version 3**. Its replaceable, dynamically linked Qt libraries include components from Qt Base, Qt Declarative (including Qt Quick, Controls and QML), Qt Multimedia and Qt SVG. Build tooling and translations may also appear in the source bundle. Read [LGPLv3](LGPL-3.0-only.txt), [GPLv3](GPL-3.0-only.txt) and the [additional notices](THIRD-PARTY.txt). This software is based in part on the work of the Independent JPEG Group. Portions of this software are copyright © The FreeType Project (www.freetype.org). All rights reserved.

## FFmpeg

Dualink uses libraries from the [FFmpeg project](https://ffmpeg.org/) **under the LGPL v2.1 or later** through Qt Multimedia. This applies to builds shipping FFmpeg. The included Windows shared libraries identify as **7.1** and use the Qt 6.8.3 distribution's configuration. Copyright © the FFmpeg developers. See [LGPLv2.1](LGPL-2.1-or-later.txt), [FFmpeg licensing information](FFmpeg-LICENSE.md) and [other applicable notices](THIRD-PARTY.txt). The desktop package does not install or launch a separate FFmpeg executable.

## Corresponding source and replacement

Obtain **Dualink-Qt-6.8.3-sources.zip** alongside the desktop binaries from the same release. This archive contains the library sources, their license files, build guidance, and SHA-256 checksums. The original archives are listed in [SOURCES.sha256](SOURCES.sha256). Upstream archives are also available from [Qt](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/) and [FFmpeg](https://github.com/FFmpeg/FFmpeg/archive/refs/tags/n7.1.tar.gz). Dualink makes no source changes to these libraries.

You may modify, debug, reverse engineer for debugging modifications, and replace the LGPL libraries with compatible versions. On Windows, close the application and replace the corresponding DLLs and matching plugins in a copy of the installation, retaining the same ABI, CPU architecture and directory layout. For a complete rebuild, follow the source application's build instructions using your compatible Qt installation. No activation keys or signatures are required by Dualink. These libraries come without warranty as specified by their respective licenses.

## 日本語

PC 版の Qt 6.8.3 は GNU LGPL v3、Qt Multimedia 用の FFmpeg 7.1 は GNU LGPL v2.1 以降に従い、共有ライブラリとして配布されます。著作権はそれぞれの権利者に帰属します。各ライセンス本文と第三者表示はこのフォルダーにあります。同じリリースの **Dualink-Qt-6.8.3-sources.zip** から、対応するライブラリのソースとビルド情報を取得できます。Dualink によるライブラリのソース変更はありません。ライブラリの改変、改変のデバッグを目的とするリバースエンジニアリング、互換版への差し替えが可能です。Windows ではアプリを終了し、配布フォルダーのコピーで同じ ABI・アーキテクチャの DLL とプラグインに差し替えてください。
