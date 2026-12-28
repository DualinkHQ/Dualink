"""Package the same ELF and SMDH used by 3dsxtool, with a silent custom banner."""
from pathlib import Path
import subprocess
import sys
import wave

if not Path("build/Dualink.3dsx").is_file():
    raise SystemExit("Run make all first")

subprocess.run([sys.executable, "tools/prepare.py", "--cia"], check=True)
with wave.open("build/silence.wav","wb") as silence:
    silence.setnchannels(1)
    silence.setsampwidth(2)
    silence.setframerate(24000)
    silence.writeframes(bytes(4800))
subprocess.run(["build/tools/bannertool", "makebanner", "-i", "assets/banner.png",
                "-a", "build/silence.wav", "-o", "build/Dualink.bnr"], check=True)
subprocess.run(["build/tools/makerom", "-target", "t", "-f", "cia", "-o", "build/Dualink.cia",
                "-rsf", "assets/app.rsf", "-elf", "build/Dualink.elf", "-icon", "build/Dualink.smdh",
                "-banner", "build/Dualink.bnr",
                "-logo", "build/prebuilt_homebrew_logo-padded.lz11"], check=True)
