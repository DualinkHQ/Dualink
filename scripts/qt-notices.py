"""Validate pinned Qt/FFmpeg sources, collect upstream notices and package sources."""

import argparse
import hashlib
import json
import posixpath
import re
import shutil
import tarfile
import urllib.request
import zipfile
from pathlib import Path

APP = Path(__file__).resolve().parents[1]
NOTICES = APP / "licenses" / "Qt"
QT_URL = "https://download.qt.io/archive/qt/6.8/6.8.3/submodules/"
FFMPEG_URL = "https://github.com/FFmpeg/FFmpeg/archive/refs/tags/n7.1.tar.gz"


def source_files(cache):
    cache.mkdir(parents=True, exist_ok=True)
    for line in (NOTICES / "SOURCES.sha256").read_text().splitlines():
        digest, filename = line.split()
        if not re.fullmatch(r"[\w.-]+", filename):
            raise ValueError("invalid archive name")
        path = cache / filename
        if not path.is_file():
            url = QT_URL + filename if filename.startswith("qt") else FFMPEG_URL
            with urllib.request.urlopen(url, timeout=180) as response, path.open("xb") as out:
                shutil.copyfileobj(response, out)
        with path.open("rb") as f:
            h = hashlib.sha256()
            for chunk in iter(lambda: f.read(1048576), b""):
                h.update(chunk)
        if h.hexdigest() != digest:
            raise ValueError(f"hash mismatch for {filename}")
        yield path


def read_files(source):
    # Work in memory. Never extract archive paths into the checkout.
    files = {}
    with tarfile.open(source, "r|*") as archive:
        for item in archive:
            name = item.name.partition("/")[2]
            tag = posixpath.basename(name).lower()
            if not item.isfile() or item.size > 2_000_000 or tag.endswith((".png", ".jpg", ".svg")):
                continue
            if name.startswith("LICENSES/") or tag == "qt_attribution.json" or any(
                term in tag for term in ("licen", "copying", "copyright", "credits")
            ):
                data = archive.extractfile(item).read()
                try:
                    files[name] = data.decode("utf-8-sig").strip()
                except UnicodeDecodeError:
                    print("Reading as Latin-1:", name)
                    files[name] = data.decode("latin-1").strip()
    return files


def collect(source, files):
    for filename in sorted(files):
        if not filename.startswith("src/") or not filename.endswith("/qt_attribution.json"):
            continue
        if filename.startswith(("src/testlib/", "src/testinternal/")):
            continue
        group = json.loads(files[filename], strict=False)
        for info in group if isinstance(group, list) else [group]:
            here = posixpath.dirname(filename)
            lines = [
                "=" * 72,
                info["Name"] + " " + str(info.get("Version", "")),
                source.name.split("-")[0] + "/" + here,
                info.get("Homepage", ""),
                info.get("LicenseId", info.get("License", "")),
                info.get("Copyright", ""),
            ]
            notices = list(info.get("LicenseFiles", []))
            if info.get("LicenseFile"):
                notices.append(info["LicenseFile"])
            if info.get("CopyrightFile"):
                notices.insert(0, info["CopyrightFile"])
            for text in notices:
                lines.append(files[posixpath.normpath(posixpath.join(here, text))])
            if not info.get("LicenseFile") and not info.get("LicenseFiles"):
                terms = re.split(" AND | OR | WITH ", info.get("LicenseId", ""))
                for term in terms:
                    if term == "LGPL-2.1-or-later":
                        lines.append("See LGPL-2.1-or-later.txt in this folder.")
                        continue
                    local = f"{here}/LICENSE.{term}.txt"
                    lines.append(files[local] if local in files else files[f"LICENSES/{term}.txt"])
            yield "\n\n".join(("\n".join(x) if isinstance(x, list) else x).strip() for x in lines if x)


def normalized(data):
    return "\n".join(line.rstrip() for line in data.splitlines()).strip() + "\n"


def check_notices(sources, refresh):
    blocks = [
        "Supplementary notices from Qt 6.8.3 and FFmpeg n7.1\n\n"
        "The component set varies by platform. Some items cover optional plugins\n"
        "or build tooling and are included for completeness. License alternatives\n"
        "apply to the components that offer them. See README.md for details."
    ]
    output = {}
    for src in sources:
        print(f"Reading {src.name}", flush=True)
        files = read_files(src)
        if src.name.startswith("qtbase"):
            for name in ("LGPL-3.0-only.txt", "GPL-3.0-only.txt"):
                output[name] = files["LICENSES/" + name]
            blocks.append(files["LICENSES/FTL.txt"])
        if src.name.startswith("FFmpeg"):
            output["LGPL-2.1-or-later.txt"] = files["COPYING.LGPLv2.1"]
            output["FFmpeg-LICENSE.md"] = files["LICENSE.md"]
        else:
            blocks.extend(collect(src, files))
    output["THIRD-PARTY.txt"] = "\n\n".join(blocks)
    for name, text in output.items():
        path = NOTICES / name
        expected = normalized(text)
        if "\ufffd" in expected:
            raise ValueError(f"unrecognized character encoding in {name}")
        if refresh:
            path.write_text(expected, encoding="utf-8", newline="\n")
        elif path.read_text(encoding="utf-8") != expected:
            raise ValueError(f"notice changed: {name}")


def package(sources, destination):
    # Stable metadata for release checksums across machines.
    inputs = [*sources, *sorted(p for p in NOTICES.iterdir() if p.is_file()),
              APP / "docs" / "qt-redistribution.md"]
    destination.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(destination, "w") as out:
        for path in inputs:
            item = zipfile.ZipInfo(path.name, (2025, 3, 28, 0, 0, 0))
            item.create_system = 3
            item.external_attr = 0o100644 << 16
            with out.open(item, "w") as sink, path.open("rb") as input_file:
                shutil.copyfileobj(input_file, sink)
    with zipfile.ZipFile(destination) as archive:
        if archive.testzip() is not None:
            raise ValueError("source ZIP verification failed")
    print(f"Wrote {destination}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, default=APP / ".work" / "qt-src")
    parser.add_argument("--zip", type=Path)
    parser.add_argument("--refresh", action="store_true")
    args = parser.parse_args()
    sources = list(source_files(args.cache))
    check_notices(sources, args.refresh)
    if args.zip:
        package(sources, args.zip)
