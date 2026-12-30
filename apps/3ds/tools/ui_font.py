# SPDX-License-Identifier: GPL-2.0-only
"""Check the bundled UI subset or recreate it with devkitPro mkbcfnt."""
from pathlib import Path
import hashlib
import struct
import subprocess
import sys
import tempfile

font = Path("assets/ui.bcfnt")
source = Path("source/strings.hpp")
digest = "68a3fc98800b2a27b371f2fb79991daf3633bd89309d4ffaa6946fd587f375b5"


def required():
    # Include symbols and the default panel labels supplied by the desktop app.
    text = source.read_text(encoding="utf-8") + "—♪◆▶→★−↑↓←×"
    text += "再生次曲消音量前コピー貼り付け元に戻すデスクトップゲームメディア"
    text += "재생다음소거량이전복사붙여넣기실행취소데스크톱게임미디어"
    text += "播放下一首静音量上复制粘贴撤销桌面游戏媒体靜複製貼復原遊戲媒體"
    text += "àâæçéèêëîïôœùûüÿÀÂÆÇÉÈÊËÎÏÔŒÙÛÜ«»’ "
    return set(range(32, 127)) | {ord(c) for c in text if ord(c) >= 128}


def coverage(data):
    if data[:4] != b"CFNT" or len(data) != struct.unpack_from("<I", data, 12)[0]:
        raise ValueError("Invalid UI font")
    # Each FINF/CMAP pointer addresses the payload, after the 8-byte block header.
    pos, = struct.unpack_from("<I", data, 44)
    found = set()
    while pos:
        first, last, method, following = struct.unpack_from("<HHH2xI", data, pos)
        if method == 0:
            found.update(range(first, last+1))
        elif method == 1:
            for code in range(first, last+1):
                if struct.unpack_from("<H", data, pos+12+2*(code-first))[0] != 0xffff:
                    found.add(code)
        elif method == 2:
            count, = struct.unpack_from("<H", data, pos+12)
            for i in range(count):
                found.add(struct.unpack_from("<H", data, pos+14+4*i)[0])
        else:
            raise ValueError("Unknown character mapping")
        if following and following <= pos:
            raise ValueError("Invalid character map chain")
        pos = following
    return found


def verify(data):
    missing = required() - coverage(data)
    if missing:
        raise ValueError("Regenerate the UI font. Missing characters: " + "".join(map(chr, sorted(missing))))
    print(f"UI font covers {len(required())} required characters")


if __name__ == "__main__":
    if len(sys.argv) == 2:
        original = Path(sys.argv[1])
        if hashlib.sha256(original.read_bytes()).hexdigest() != digest:
            raise SystemExit("Expected NotoSansCJKjp-Regular.otf as documented in README.md")
        with tempfile.TemporaryDirectory() as temp:
            codes = Path(temp) / "codepoints.txt"
            codes.write_text(" ".join(hex(n) for n in sorted(required())), encoding="ascii")
            output = Path(temp) / "ui.bcfnt"
            subprocess.run(["mkbcfnt", "-s", "15", "-w", codes, "-o", output, original], check=True)
            verify(output.read_bytes())
            data = bytearray(output.read_bytes())
            # mkbcfnt 2.3.0 leaves FINF.defaultWidth uninitialized. Use the
            # replacement glyph's actual advance for deterministic output.
            replacement, = struct.unpack_from("<H", data, 30)
            widths, = struct.unpack_from("<I", data, 40)
            start, end = struct.unpack_from("<HH", data, widths)
            if not start <= replacement <= end:
                raise ValueError("Missing replacement glyph metrics")
            offset = widths + 8 + 3*(replacement-start)
            data[32:35] = data[offset:offset+3]
            font.write_bytes(data)
    else:
        verify(font.read_bytes())
