#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
set -euo pipefail
jobs="${1:-2}"
if [[ ! -f Makefile || ! -f ../../libs/protocol/wire.hpp ]]; then
    echo "Run in apps/3ds" >&2
    exit 1
fi
cache="${XDG_CACHE_HOME:-$HOME/.cache}/dualink-sdk-1/env"
if [[ -z "${DEVKITPRO:-}" ]]; then
    if [[ -x /opt/devkitpro/devkitARM/bin/arm-none-eabi-g++ ]]; then
        export DEVKITPRO=/opt/devkitpro
    elif [[ -x "$cache/opt/devkitpro/devkitARM/bin/arm-none-eabi-g++" ]]; then
        export DEVKITPRO="$cache/opt/devkitpro"
        export PATH="$PATH:$cache/usr/bin"
    fi
fi
if [[ -n "${DEVKITPRO:-}" ]]; then
    make -j"$jobs" all direct
elif command -v docker >/dev/null; then
    python3 tools/prepare.py
    docker run --rm --user "$(id -u):$(id -g)" --network none \
        -v "$(realpath ../..):/repo" -w /repo/apps/3ds \
        devkitpro/devkitarm@sha256:116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5 \
        make -j"$jobs" all direct
else
    echo "Install devkitPro 3ds-dev and 3ds-libjpeg-turbo in WSL, or enable Docker with WSL integration." >&2
    exit 1
fi
python3 tools/package.py
python3 tools/verify.py
python3 tools/package.py --direct
python3 tools/verify.py --direct
