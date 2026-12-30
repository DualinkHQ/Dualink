# SPDX-License-Identifier: GPL-2.0-only
"""Cross-check the package against the exact build inputs. No signature claim."""
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import ui_font
import home_banner

root = Path("build")
title = "000400000fd41b00"

def check(ok, reason):
    if not ok:
        raise RuntimeError(reason)

def artifact(ext):
    return (root / f"Dualink.{ext}").read_bytes()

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
for end, width in ((0x24c0,24), (0x36c0,48)):
    pixels = icon[end-width*width*2:end]
    # SMDH stores RGB565 pixels in 8x8 Morton-ordered tiles.
    last = width // 8 - 1
    corners = (0, last * 64 + 21, last * width * 8 + 42, width * width - 1)
    check(all(struct.unpack_from("<H", pixels, i * 2)[0] for i in corners), "black icon corners")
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
                             "--decompresscode", str(root/"Dualink.cia")],
                            check=True, capture_output=True, text=True).stdout
    version = Path("../../libs/protocol/version.hpp").read_text(encoding="ascii")
    release = re.search(r'DUALINK_VERSION "(\d+\.\d+\.\d+)"', version).group(1)
    check(re.search(r"TitleVersion:\s+"+re.escape(release)+r"\s", report), "Wrong CIA version")
    check(re.search(r"RomFS size:\s+0x0+\b",report,re.I), "Unexpected RomFS in CIA")
    for pattern in (r"CiaHeader:", r"TitleId:\s+"+title, r"Program id:\s+"+title,
                    r"Name:\s+Dualink", r"Logo size:\s+0x0*2000\b", r"IsSnakeOnly:\s+false",
                    r"Main thread priority:\s+48",r"Code stack size:\s+0x00040000",
                    r"Direct SDMC", r"soc:U", r"ssl:C", r"mvd:STD", r"dsp::DSP"):
        check(re.search(pattern,report,re.I), "CIA metadata mismatch: "+pattern)
    check(bool(re.search(r"\bam:u\b", report)), "Missing SD update service")
    check(not re.search(r"am:(net|sys)\b", report), "Unexpected AM service")
    check(bool(re.search(r"\bptm:sysm\b", report)), "Missing ptm:sysm access")
    expected_logo = (root/"prebuilt_homebrew_logo-padded.lz11").read_bytes()
    check(logo.is_file() and len(expected_logo) == 0x2000 and logo.read_bytes() == expected_logo,
          "CIA launch logo missing or altered")
    check(re.search(r"Logo hash:\s+"+hashlib.sha256(expected_logo).hexdigest(),report,re.I),
          "NCCH launch logo hash mismatch")
    check((extracted/"icon.bin").read_bytes() == icon, "CIA icon mismatch")
    check((extracted/"banner.bin").read_bytes() == artifact("bnr"), "CIA banner mismatch")
    model = home_banner.decompress(artifact("bnr")[0x88:])
    check(model == (root/"home.cgfx").read_bytes(), "3D banner mismatch")
    check(struct.unpack_from("<I", model, 0xe48)[0] > 80, "flat banner")
    code = (extracted/"code.bin").read_bytes()
    loader_calls = {51, 52, 82, 84, 85, 102, 112, 113, 114, 123, 125}
    calls = system_calls(exheader.read_bytes())
    for required in (b"Dualink.update", b"Dualink.cia", b"Dualink.3dsx", b"https://github.com/DualinkHQ/Dualink/releases", b"-----BEGIN CERTIFICATE-----"):
        check(required in code and required in binary, "Missing updater dependency: " + str(required))
    font = ui_font.font.read_bytes()
    ui_font.verify(font)
    check(font in code and font in binary, "Missing embedded UI font")
    for name in ("日本語", "한국어", "简体中文", "繁體中文", "Français"):
        check(name.encode("utf-8") in code and name.encode("utf-8") in binary, "Language missing: " + name)
    payloads = sorted(Path("assets/ntr").glob("ntr.hr.*.bin"))
    check(len(payloads) == 7, "Expected seven NTR-HR payloads")
    check(loader_calls <= calls, "Loader system calls missing")
    check(b"ntr.hr.boot.bin" in code, "NTR loader data missing")
    check(all(payload.read_bytes() in code and payload.read_bytes() in binary
              for payload in payloads), "NTR payload missing from build")
    check(b"Open viewer on PC" not in code, "Legacy PC viewer request present")
    for address, segment, _ in segments:
        check(code[address:address+len(segment)]==segment,"CIA code and ELF disagree")

print("Verified ARM ELF segments, 3DSX, SMDH, CIA, launch logo, ExeFS, banner and title ID",title)
lines=[]
for extension in ("3dsx","cia"):
    data=artifact(extension)
    lines.append(f"{hashlib.sha256(data).hexdigest()}  Dualink.{extension}")
    print(f"Dualink.{extension}  {len(data)} bytes")
(root/"SHA256SUMS").write_text("\n".join(lines)+"\n",encoding="ascii")
