# SPDX-License-Identifier: GPL-2.0-only
"""Package the same ELF and SMDH used by 3dsxtool, with a silent custom banner."""
import argparse
from pathlib import Path
import subprocess
import sys
import wave

parser = argparse.ArgumentParser()
parser.add_argument("--direct", action="store_true", help="Create the viewer handoff CIA without the NTR loader")
args = parser.parse_args()

outdir = Path("build/direct" if args.direct else "build")
if not (outdir/"Dualink.3dsx").is_file():
    raise SystemExit("Build the selected 3DSX first")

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

if args.direct:
    config = Path("assets/app.rsf").read_text()
    # Keep the viewer-only build free of the loader's additional capabilities.
    for line in ("    - ptm:sysm\n", "    OpenProcess: 51\n", "    OpenThread: 52\n",
                 "    InvalidateProcessDataCache: 82\n", "    FlushProcessDataCache: 84\n",
                 "    StartInterProcessDma: 85\n", "    GetThreadList: 102\n",
                 "    ControlProcessMemory: 112\n", "    MapProcessMemory: 113\n",
                 "    UnmapProcessMemory: 114\n", "    Backdoor: 123\n",
                 "    QueryProcessMemory: 125\n"):
        if line not in config:
            raise SystemExit("Missing expected app.rsf entry: " + line.strip())
        config = config.replace(line, "")
    rsf = outdir/"app.rsf"
    rsf.write_text(config)
    make_cia(rsf, outdir/"Dualink.cia")
else:
    make_cia("assets/app.rsf", "build/Dualink.cia")
