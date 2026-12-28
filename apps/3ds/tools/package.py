# SPDX-License-Identifier: GPL-2.0-only
"""Package the same ELF and SMDH used by 3dsxtool, with a silent custom banner."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile
import wave

parser = argparse.ArgumentParser()
mode = parser.add_mutually_exclusive_group()
mode.add_argument("--direct", action="store_true", help="Create the viewer handoff CIA without a launcher")
mode.add_argument("--local-selector", type=Path,
                    help="Build a separate personal CIA using your copy of the regular NTR-HR v0.3.9.0 selector")
args = parser.parse_args()

outdir = Path("build/direct" if args.direct else "build")
if not (outdir/"Dualink.3dsx").is_file():
    raise SystemExit("Build the selected 3DSX first")

if args.local_selector:
    with args.local_selector.open("rb") as source:
        content = source.read(2040769)
    if len(content) != 2040768 or hashlib.sha256(content).hexdigest() != (
            "eed19b0e5c9a47a0f17863bee70d3322b8ac536b98c566762880951e668be82d"):
        raise SystemExit("Expected the unmodified regular BootNTR Selector from NTR-HR v0.3.9.0")

subprocess.run([sys.executable, "tools/prepare.py", "--cia"], check=True)
with wave.open("build/silence.wav","wb") as silence:
    silence.setnchannels(1)
    silence.setsampwidth(2)
    silence.setframerate(24000)
    silence.writeframes(bytes(4800))
subprocess.run(["build/tools/bannertool", "makebanner", "-i", "assets/banner.png",
                "-a", "build/silence.wav", "-o", "build/Dualink.bnr"], check=True)


def make_cia(rsf, out):
    subprocess.run(["build/tools/makerom", "-target", "t", "-f", "cia", "-o", str(out),
                    "-rsf", str(rsf), "-elf", str(outdir/"Dualink.elf"), "-icon", "build/Dualink.smdh",
                    "-banner", "build/Dualink.bnr",
                    "-logo", "build/prebuilt_homebrew_logo-padded.lz11"], check=True)


if args.local_selector:
    # Never mix personal files into the standard build or CI artifacts.
    with tempfile.TemporaryDirectory(dir="build") as temp:
        folder = Path(temp)
        files = folder/"romfs"
        files.mkdir()
        (files/"BootNTRSelector-PabloMK7-Banner.cia").write_bytes(content)
        rsf = folder/"app.rsf"
        rsf.write_text(Path("assets/app.rsf").read_text() + f"\nRomFs:\n  RootPath: {files.as_posix()}\n")
        make_cia(rsf, folder/"Dualink.cia")
        subprocess.run([sys.executable, "tools/verify.py", "--local-cia", str(folder/"Dualink.cia")], check=True)
        dest = Path("build/local")
        dest.mkdir(exist_ok=True)
        (folder/"Dualink.cia").replace(dest/"Dualink.cia")
        print("Local setup package:", dest/"Dualink.cia")
elif args.direct:
    config = Path("assets/app.rsf").read_text()
    rsf = outdir/"app.rsf"
    rsf.write_text(config.replace("    - am:u\n", "").replace("    applications: 0x0004013000001502\n", ""))
    make_cia(rsf, outdir/"Dualink.cia")
else:
    make_cia("assets/app.rsf", "build/Dualink.cia")
