# SPDX-License-Identifier: GPL-2.0-only
"""Run in a scratch directory. Optionally pass an already downloaded, regular release CIA."""
from pathlib import Path
import subprocess
import sys
import tempfile

with tempfile.TemporaryDirectory() as root:
    args = [str(Path("build/selector-test").resolve())]
    if len(sys.argv) > 1:
        args.append(str(Path(sys.argv[1]).resolve(strict=True)))
    subprocess.run(args,check=True,cwd=root,timeout=30)
