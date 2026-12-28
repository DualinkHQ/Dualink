# SPDX-License-Identifier: GPL-2.0-only
"""Cross-check both packages against the exact build inputs. No signature claim."""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import tempfile

root = Path("build")
parser = argparse.ArgumentParser()
mode = parser.add_mutually_exclusive_group()
mode.add_argument("--local-cia", type=Path)
mode.add_argument("--direct", action="store_true")
args = parser.parse_args()
local = args.local_cia
outdir = root/"direct" if args.direct else root
title = "000400000fd41b00"

def check(ok, reason):
    if not ok:
        raise RuntimeError(reason)

def artifact(ext):
    directory = root if ext in ("smdh", "bnr") else outdir
    return (directory / f"Dualink.{ext}").read_bytes()

elf = artifact("elf")
check(elf[:6] == b"\x7fELF\x01\x01", "expected ELF32 little-endian")
machine, entry, phoff = struct.unpack_from("<H4xII",elf,18)
check(machine == 40 and entry == 0x100000, "unexpected ARM entry point")
phsize, phcount = struct.unpack_from("<HH",elf,42)
segments = []
for i in range(phcount):
    kind, offset, vaddr, _, size, memsz, flags = struct.unpack_from("<7I",elf,phoff+i*phsize)
    if kind == 1:
        check(offset+size <= len(elf) and size <= memsz, "truncated ELF")
        segments.append((vaddr-entry,elf[offset:offset+size],flags))
check(len(segments)==3 and segments[0][2]&1 and len(segments[0][1])>32768, "invalid load segments")
icon = artifact("smdh")
check(len(icon)==0x36c0 and icon[:4]==b"SMDH" and "Dualink".encode("utf-16le") in icon,"metadata")
check(len(set(icon[-4608:]))>8, "empty icon")
binary = artifact("3dsx")
check(binary[:4]==b"3DSX","3DSX magic")
header, relocation = struct.unpack_from("<HH",binary,4)
code, rodata, data, bss, start, size = struct.unpack_from("<6I",binary,16)
check(header >= 44 and relocation >= 8 and bss <= data and code >= 32768 and rodata>0, "3DSX header")
check(header + 3*relocation + code+rodata+data-bss <= start and start+size <= len(binary),
      "3DSX boundaries")
check(binary[start:start+size] == icon, "3DSX metadata mismatch")

with tempfile.TemporaryDirectory(dir=root) as temporary:
    base = Path(temporary)
    extracted = base/"exefs"
    logo = base/"launch.lz11"
    romfs = base/"romfs"
    extra = ["--romfsdir="+str(romfs)] if local else []
    report = subprocess.run([str(root/"tools/ctrtool"), "--exefsdir="+str(extracted),
                             "--logo="+str(logo), "--decompresscode", *extra, str(local or outdir/"Dualink.cia")],
                            check=True, capture_output=True, text=True).stdout
    if local:
        installer = romfs/"BootNTRSelector-PabloMK7-Banner.cia"
        check(list(romfs.rglob("*")) == [installer], "Unexpected local setup files")
        check(hashlib.sha256(installer.read_bytes()).hexdigest() ==
              "eed19b0e5c9a47a0f17863bee70d3322b8ac536b98c566762880951e668be82d",
              "Local selector verification failed")
    else:
        check(re.search(r"RomFS size:\s+0x0+\b",report,re.I), "Unwanted RomFS in standard CIA")
    for pattern in (r"CiaHeader:", r"TitleId:\s+"+title, r"Program id:\s+"+title,
                    r"Name:\s+Dualink", r"Logo size:\s+0x0*2000\b", r"IsSnakeOnly:\s+false",
                    r"Main thread priority:\s+48",r"Code stack size:\s+0x00040000",
                    r"Direct SDMC", r"soc:U", r"ssl:C", r"mvd:STD", r"dsp::DSP"):
        check(re.search(pattern,report,re.I), "CIA metadata mismatch: "+pattern)
    check(bool(re.search(r"\bam:u\b", report)) != args.direct, "Unexpected AM user access")
    check(not re.search(r"am:(net|sys)\b", report), "unexpected AM service")
    expected_logo = (root/"prebuilt_homebrew_logo-padded.lz11").read_bytes()
    check(logo.is_file() and len(expected_logo) == 0x2000 and logo.read_bytes() == expected_logo,
          "CIA launch logo missing or altered")
    check(re.search(r"Logo hash:\s+"+hashlib.sha256(expected_logo).hexdigest(),report,re.I),
          "NCCH launch logo hash mismatch")
    check((extracted/"icon.bin").read_bytes() == icon, "CIA icon mismatch")
    check((extracted/"banner.bin").read_bytes() == artifact("bnr"), "CIA banner mismatch")
    code = (extracted/"code.bin").read_bytes()
    if args.direct:
        check(b"BootNTR" not in code and b"BootNTR" not in binary, "Launcher data present")
        check(b"Open viewer on PC" in code, "Viewer handoff missing")
        check("selector.o" not in (outdir/"Dualink.map").read_text(), "Launcher linked")
    for address, segment, _ in segments:
        check(code[address:address+len(segment)]==segment,"CIA code and ELF disagree")

print("Verified ARM ELF segments, 3DSX, SMDH, CIA, launch logo, ExeFS, banner and title ID",title)
if local:
    print("Verified local selector in RomFS",hashlib.sha256(local.read_bytes()).hexdigest())
    raise SystemExit(0)
lines=[]
for extension in ("3dsx","cia"):
    data=artifact(extension)
    lines.append(f"{hashlib.sha256(data).hexdigest()}  Dualink.{extension}")
    print(f"Dualink.{extension}  {len(data)} bytes")
(outdir/"SHA256SUMS").write_text("\n".join(lines)+"\n",encoding="ascii")
