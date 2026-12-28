"""Build the desktop fallback subset from the same pinned source as the 3DS.
Run with Python 3 and fonttools 4.65.0. No font tools are needed to build the app.
"""
import hashlib
from pathlib import Path
import sys

from fontTools import subset
from fontTools.ttLib import TTFont


def main():
    root = Path(__file__).resolve().parents[1]
    desktop = root / "apps/desktop"
    source = Path(sys.argv[1])
    if hashlib.sha256(source.read_bytes()).hexdigest() != "68a3fc98800b2a27b371f2fb79991daf3633bd89309d4ffaa6946fd587f375b5":
        raise SystemExit("Expected NotoSansCJKjp-Regular.otf")
    points = set(range(32,127))
    for folder in [desktop, root / "libs/viewer"]:
        for path in folder.glob("*.qml"):
            points.update(ord(c) for c in path.read_text(encoding="utf-8") if ord(c) >= 128)
    font = TTFont(source, recalcTimestamp=False)
    keep = points.intersection(font.getBestCmap())
    missing = sorted(p for p in points-keep if p >= 0x3000)
    if missing:
        raise SystemExit("Missing glyphs: " + "".join(map(chr, missing)))
    options = subset.Options()
    options.hinting = False
    options.layout_features = []
    sub = subset.Subsetter(options=options)
    sub.populate(unicodes=keep)
    sub.subset(font)
    family = "Dualink UI CJK"
    psname = "DualinkUICJK-Regular"
    names = font["name"]
    for idx, value in [(1,family), (3,psname), (4,family), (6,psname)]:
        names.setName(value,idx,3,1,0x409)
    cff = font["CFF "].cff
    cff.fontNames[0] = psname
    cff.topDictIndex[0].FamilyName = family
    cff.topDictIndex[0].FullName = family
    output = desktop / "ui-cjk.otf"
    font.save(output)
    assert keep <= set(TTFont(output).getBestCmap())
    print(f"Verified {len(keep)} desktop UI code points")


if __name__ == "__main__":
    main()
