#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-only
set -euo pipefail
# Rebuild the pinned client TLS profile for the native integration test.
test -f build/.prepared || python3 tools/prepare.py
sdk=build/host-tls
mkdir -p "$sdk"
tar -xf build/mbedtls-3.6.8.tar.bz2 --strip-components=1 -C "$sdk"
cp source/tls_config.h "$sdk/include/mbedtls/mbedtls_config.h"
make -C "$sdk/library" clean >/dev/null
make -j4 -C "$sdk/library" CC=gcc AR=ar CFLAGS="-O1 -g -fsanitize=address,undefined" libmbedtls.a libmbedx509.a libmbedcrypto.a >build/host-tls.log
flags=(-std=c++17 -I../../libs/protocol -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie)
g++ "${flags[@]}" tools/check.cpp -o build/host-check
g++ "${flags[@]}" -DDUALINK_LOOPBACK_TEST -Itools/host -Isource -I"$sdk/include" \
     tools/host/client.cpp tools/host/storage_checks.cpp source/link.cpp source/storage.cpp -pthread -Wl,--wrap=rename \
     -L"$sdk/library" -lmbedtls -lmbedx509 -lmbedcrypto -o build/client-test
g++ "${flags[@]}" -Isource/ntr tools/host/ntr-payload-test.cpp source/ntr/payload_patch.cpp \
     -o build/ntr-payload-test
export UBSAN_OPTIONS=halt_on_error=1
build/host-check
python3 tools/host/ntr-payload-test.py
python3 tools/host/interoperability.py
