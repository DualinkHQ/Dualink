# SPDX-License-Identifier: GPL-2.0-only
"""Package the same ELF and SMDH used by 3dsxtool, with a silent custom banner."""
from pathlib import Path
import subprocess
import sys
import wave
import home_banner
import re

outdir = Path("build")
if not (outdir/"Dualink.3dsx").is_file():
    raise SystemExit("Build the 3DSX first")

subprocess.run([sys.executable, "tools/prepare.py", "--cia"], check=True)
with wave.open("build/silence.wav","wb") as silence:
    silence.setnchannels(1)
    silence.setsampwidth(2)
    silence.setframerate(24000)
    silence.writeframes(bytes(4800))
subprocess.run(["build/tools/bannertool", "makebanner", "-i", "assets/banner.png",
                "-a", "build/silence.wav", "-o", "build/template.bnr"], check=True)
home_banner.build("build/template.bnr", "build/home.cgfx")
subprocess.run(["build/tools/bannertool", "makebanner", "-ci", "build/home.cgfx",
                "-a", "build/silence.wav", "-o", "build/Dualink.bnr"], check=True)
version = Path("../../libs/protocol/version.hpp").read_text(encoding="ascii")
major, minor, patch = map(int, re.search(r'DUALINK_VERSION "(\d+)\.(\d+)\.(\d+)"', version).groups())
if major > 63 or minor > 63 or patch > 15:
    raise SystemExit("CIA version fields exceed 6/6/4 bits")
title_version = (major << 10) | (minor << 4) | patch
spec = Path("assets/app.rsf").read_text(encoding="utf-8")
(outdir/"release.rsf").write_text(re.sub(r"RemasterVersion: \d+", f"RemasterVersion: {title_version}", spec))
subprocess.run(["build/tools/makerom", "-ver", str(title_version), "-target", "t", "-f", "cia", "-o", "build/Dualink.cia",
                "-rsf", "build/release.rsf", "-elf", "build/Dualink.elf",
                "-icon", "build/Dualink.smdh", "-banner", "build/Dualink.bnr",
                "-logo", "build/prebuilt_homebrew_logo-padded.lz11"], check=True)
