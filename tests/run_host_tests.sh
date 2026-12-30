#!/bin/sh
# Host-side regression tests (no PS3, no Cell SDK): payload packaging guards and
# the Xbox-to-PS3 ESP32 bridge payload regressions.
set -eu

cd "$(dirname "$0")/.."
mkdir -p /tmp/opencode
python3 tests/test_kernel_packaging.py
CC=${CC:-gcc}
CFLAGS="-std=c99 -O2 -Wall -Wextra -Werror -fno-builtin -I tests/stubs"
CFLAGS="$CFLAGS -I ../xbox2ps3/main -I ../xbox2ps3/main/bt/core"
CFLAGS="$CFLAGS -I ../xbox2ps3/main/bt/xbox -I ../xbox2ps3/main/bt/ps3"
CFLAGS="$CFLAGS -I ../xbox2ps3/main/input -I ../xbox2ps3/main/diag"
CFLAGS="$CFLAGS -I ../xbox2ps3/main/system -I ../xbox2ps3/main/status"
CFLAGS="$CFLAGS -I ../xbox2ps3/main/display"

exe="/tmp/opencode/test_bridge.test"
"$CC" $CFLAGS tests/test_bridge.c \
    ../xbox2ps3/main/bt/ps3/ps3_protocol.c \
    ../xbox2ps3/main/input/xbox_hid_parse.c \
    ../xbox2ps3/main/input/controller_mapping.c \
    -o "$exe"
"$exe"

echo "PASS host tests (payload packaging, bridge PS-button/battery/rumble)"
