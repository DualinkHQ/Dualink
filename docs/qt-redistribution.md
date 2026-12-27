# Shipping the Qt desktop package

Keep **Dualink-Qt-6.8.3-sources.zip** available under the same release as each desktop binary. Do not publish a binary without the matching library source archive and notices. The tool below uses Python 3.10+ and the standard library. It checks the pinned archive digests before processing. It does not fetch, install or run a compiler.

```powershell
python scripts/qt-notices.py --cache .work/qt-src --zip .work/Dualink-Qt-6.8.3-sources.zip
```

Keep `licenses/Qt` in installed copies. The script verifies generated notices against the checked-in files. For a version change, audit the distribution, update the SHA-256 list and notice text, then run with `--refresh` and review the diff. Check the final packaged files against deployment output. Additional libraries, OpenGL software fallback, VC runtime files and third-party codecs may require separate redistribution terms. The Qt build-system component is bundled as source for rebuilds. Tools that generate shaders are separate from the deployed shared runtime.

## Qt 6.8.3

The source archive includes unmodified [Qt submodules](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/). Use the official [Windows build guide](https://doc.qt.io/qt-6.8/windows-building.html) or the guide for your system. A Windows example in an x64 MSVC developer shell with CMake, Ninja, Python, Perl and the Windows SDK available follows. Extract the tarballs first and use short paths without spaces.

```powershell
$src = (Get-Location).Path
$prefix = Join-Path $src 'qt-install'
New-Item -ItemType Directory build-qtbase
Set-Location build-qtbase
& "$src/qtbase-everywhere-src-6.8.3/configure.bat" -prefix $prefix -opensource -confirm-license -release -shared -nomake examples -nomake tests
cmake --build . --parallel
cmake --install .
Set-Location $src
foreach ($name in 'qtshadertools','qtsvg','qtdeclarative','qtmultimedia') {
    cmake -S "$name-everywhere-src-6.8.3" -B "build-$name" -G Ninja "-DCMAKE_PREFIX_PATH=$prefix" -DCMAKE_BUILD_TYPE=Release
    cmake --build "build-$name" --parallel
    cmake --install "build-$name"
}
```

Point `FFMPEG_DIR` at the matching FFmpeg installation before configuring Qt Multimedia. Rebuilds using these instructions are for ABI-compatible replacement. Reproducing Qt's complete binary production environment is a separate task.

## FFmpeg n7.1

The MSVC build uses the archive specified by [Qt's provisioning script](https://github.com/qt/qt5/blob/v6.8.3/coin/provisioning/common/windows/install-ffmpeg.ps1). The downloaded source archive matched that script's checksum and has a SHA-256 entry in SOURCES.sha256. The Qt 6.8.3 Windows avutil library reported LGPL version 2.1 or later and the configuration below. Build from the source tree using an MSVC developer environment with an MSYS2 shell, make and NASM available. The separate [build flags](https://github.com/qt/qt5/blob/v6.8.3/coin/provisioning/common/shared/ffmpeg_config_options.txt) are also published by Qt.

```sh
./configure --prefix=installed --disable-programs --disable-doc --disable-debug --enable-network --disable-lzma --enable-pic --disable-vulkan --disable-v4l2-m2m --disable-decoder=truemotion1 --toolchain=msvc --enable-shared --disable-static
make
make install
```

These notices apply to the matching libraries distributed with the app. Recheck any new backend, target, package source or FFmpeg configuration against [Qt licensing](https://doc.qt.io/qt-6.8/licensing.html) and [FFmpeg's guidance](https://ffmpeg.org/legal.html).
