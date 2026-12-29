#!/bin/sh
# Host-side regression tests (no PS3, no Cell SDK): compiles the real
# config.c / passthru.c against tests/stubs and runs the checks.
set -eu

cd "$(dirname "$0")/.."
mkdir -p /tmp/opencode
python3 tests/test_kernel_packaging.py
CC=${CC:-gcc}
CFLAGS="-std=c99 -O2 -Wall -Wextra -Werror -fno-builtin -I tests/stubs"

run_test() {
	src="$1"
	shift
	exe="/tmp/opencode/$(basename "$src" .c).test"
	"$CC" $CFLAGS "$src" "$@" -o "$exe"
	"$exe"
}

run_test tests/test_paired_store.c src/paired_store.c
run_test tests/test_native_persistence.c src/paired_store.c src/paired_store_fs.c
run_test tests/test_config.c tests/run_config.c
run_test tests/test_bt_native.c tests/run_stubs.c
run_test tests/test_kernel_reconnect.c ../xbox2ps3/main/ps3_protocol.c \
    ../xbox2ps3/main/xbox_hid_parse.c ../xbox2ps3/main/controller_mapping.c

echo "PASS host policy tests (config defaults/fallbacks, legacy safety guards, BT combos)"
