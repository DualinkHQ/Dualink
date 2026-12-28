# SPDX-License-Identifier: GPL-2.0-only
"""Exercise the production payload patcher against the bundled NTR-HR files."""
from pathlib import Path
import subprocess
import tempfile

app = Path.cwd()
with tempfile.TemporaryDirectory() as output:
    subprocess.run([str((app/"build/ntr-payload-test").resolve()),
                    str((app/"assets/ntr").resolve()), output], check=True, timeout=30)
