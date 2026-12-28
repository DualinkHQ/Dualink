# SPDX-License-Identifier: GPL-2.0-only
"""Fetch only pinned dependencies. Extract no executables from unverified archives."""
import hashlib
from pathlib import Path
import shutil
import sys
import tarfile
import urllib.request
import zipfile

out = Path("build")
out.mkdir(exist_ok=True)
tools = out / "tools"
tools.mkdir(exist_ok=True)

def fetch(url, digest):
    path = out / url.split("/")[-1]
    if not path.is_file():
        temp = path.with_suffix(".part")
        with urllib.request.urlopen(url, timeout=90) as source, temp.open("wb") as dest:
            shutil.copyfileobj(source, dest)
        temp.replace(path)
    if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        raise RuntimeError("Wrong SHA256 for " + str(path))
    return path

if "--cia" in sys.argv:
    # HOME reads this asset before the application starts. The SMDH and
    # banner shown when selecting a title are separate files.
    fetch("https://raw.githubusercontent.com/yellows8/ctr-logobuilder/"
          "3f69b644d8c26d69da0de8e479140c12fdbd5f2b/prebuilt_homebrew_logo-padded.lz11",
          "39289fce78aba33683a3727d3ce689480df09231d429b47fa82afd022e0b7b77")
    for binary, version, checksum in (
        ("makerom", "0.19.0", "287b809dec064e0ad597e3d272c49ecb7eed41693d5ee6fef9d8a8aa24c2497e"),
        ("ctrtool", "1.3.0", "f553194b0ab2b539457160231cf5651c554e148f17ec960fae63424e82582aa8")
    ):
        tag = f"{binary}-v{version}"
        url = f"https://github.com/3DSGuy/Project_CTR/releases/download/{tag}/{tag}-ubuntu_x86_64.zip"
        with zipfile.ZipFile(fetch(url, checksum)) as archive:
            (tools / binary).write_bytes(archive.read(binary))
        (tools / binary).chmod(0o755)
    url = "https://github.com/carstene1ns/3ds-bannertool/releases/download/1.2.3/bannertool-1.2.3-linux.tar.gz"
    with tarfile.open(fetch(url, "748519d200519db18e9fd00c332ac32f5411e41230258291e89953a76c1f7155")) as archive:
        (tools / "bannertool").write_bytes(archive.extractfile("bannertool-1.2.3-linux/bannertool").read())
    (tools / "bannertool").chmod(0o755)
else:
    url = "https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.8/mbedtls-3.6.8.tar.bz2"
    with tarfile.open(fetch(url, "bc54b818e87f49c0b3281dd85d24adaede0e63b4e822e3fbd49c005a38b9595b")) as archive:
        archive.extractall(out, filter="data")
    probe = Path("assets/probe.h264").read_bytes()
    (out / "probe.h").write_text("static constexpr unsigned char probe[] = {" +
                                  ",".join(map(str, probe)) + "};\n")
    (out / ".prepared").touch()
