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
parser.add_argument("--direct", action="store_true")
args = parser.parse_args()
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

def system_calls(data):
    allowed = set()
    base = 0x200 + 0x170
    for i in range(28):
        word = struct.unpack_from("<I", data, base + i * 4)[0]
        if 0xF00 <= (word >> 20) <= 0xF7F:
            index, mask = (word >> 24) & 7, word & 0xFFFFFF
            allowed.update(index * 24 + bit for bit in range(24) if mask & (1 << bit))
    return allowed

with tempfile.TemporaryDirectory(dir=root) as temporary:
    base = Path(temporary)
    extracted = base/"exefs"
    logo = base/"launch.lz11"
    exheader = base/"exheader.bin"
    report = subprocess.run([str(root/"tools/ctrtool"), "--exefsdir="+str(extracted),
                             "--exheader="+str(exheader), "--logo="+str(logo),
                             "--decompresscode", str(outdir/"Dualink.cia")],
                            check=True, capture_output=True, text=True).stdout
    check(re.search(r"RomFS size:\s+0x0+\b",report,re.I), "Unexpected RomFS in CIA")
    for pattern in (r"CiaHeader:", r"TitleId:\s+"+title, r"Program id:\s+"+title,
                    r"Name:\s+Dualink", r"Logo size:\s+0x0*2000\b", r"IsSnakeOnly:\s+false",
                    r"Main thread priority:\s+48",r"Code stack size:\s+0x00040000",
                    r"Direct SDMC", r"soc:U", r"ssl:C", r"mvd:STD", r"dsp::DSP"):
        check(re.search(pattern,report,re.I), "CIA metadata mismatch: "+pattern)
    check(not re.search(r"am:(u|net|sys)\b", report), "Unexpected AM service")
    check(bool(re.search(r"\bptm:sysm\b", report)) != args.direct, "Unexpected ptm:sysm access")
    expected_logo = (root/"prebuilt_homebrew_logo-padded.lz11").read_bytes()
    check(logo.is_file() and len(expected_logo) == 0x2000 and logo.read_bytes() == expected_logo,
          "CIA launch logo missing or altered")
    check(re.search(r"Logo hash:\s+"+hashlib.sha256(expected_logo).hexdigest(),report,re.I),
          "NCCH launch logo hash mismatch")
    check((extracted/"icon.bin").read_bytes() == icon, "CIA icon mismatch")
    check((extracted/"banner.bin").read_bytes() == artifact("bnr"), "CIA banner mismatch")
    code = (extracted/"code.bin").read_bytes()
    loader_calls = {51, 52, 82, 84, 85, 102, 112, 113, 114, 123, 125}
    calls = system_calls(exheader.read_bytes())
    payloads = sorted(Path("assets/ntr").glob("ntr.hr.*.bin"))
    check(len(payloads) == 7, "Expected seven NTR-HR payloads")
    if args.direct:
        check(not (loader_calls & calls), "Unexpected loader system calls")
        check(b"ntr.hr.boot.bin" not in code and b"ntr.hr.boot.bin" not in binary,
              "NTR loader data present")
        check(all(payload.read_bytes() not in code and payload.read_bytes() not in binary
                  for payload in payloads), "NTR payload present in Direct build")
        check(b"Open viewer on PC" not in code and b"Return to HOME" in code
              and b"Back to Dualink" in code, "Unexpected Direct viewer actions")
        symbols = (outdir/"Dualink.map").read_text()
        check("ntr_launcher.o" not in symbols and "ntr_launch.o" not in symbols,
              "NTR loader linked")
    else:
        check(loader_calls <= calls, "Loader system calls missing")
        check(b"ntr.hr.boot.bin" in code, "NTR loader data missing")
        check(all(payload.read_bytes() in code and payload.read_bytes() in binary
                  for payload in payloads), "NTR payload missing from standard build")
        check(b"Open viewer on PC" not in code, "Unexpected viewer handoff in standard build")
    for address, segment, _ in segments:
        check(code[address:address+len(segment)]==segment,"CIA code and ELF disagree")

print("Verified ARM ELF segments, 3DSX, SMDH, CIA, launch logo, ExeFS, banner and title ID",title)
lines=[]
for extension in ("3dsx","cia"):
    data=artifact(extension)
    lines.append(f"{hashlib.sha256(data).hexdigest()}  Dualink.{extension}")
    print(f"Dualink.{extension}  {len(data)} bytes")
(outdir/"SHA256SUMS").write_text("\n".join(lines)+"\n",encoding="ascii")
