#!/usr/bin/env bash
# Experimental open-source VSH build. Never overwrites release/console files.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
: "${PS3DEV:?Source the separate PS3DK env.sh first}"
: "${PS3DK:?Source the separate PS3DK env.sh first}"
out="${1:-$root/build/paired-store-hardening-20261229/ps3dk-candidate}"
mkdir -p "$out"
out="$(cd "$out" && pwd)"
cc="$PS3DEV/ppu/bin/powerpc64-ps3-elf-gcc"
checker="$PS3DEV/bin/prx-gen"
for path in "$cc" "$checker" "$PS3DK/ppu/lib/libsys_fs_stub.a" \
    "$PS3DK/ppu/lib/liblv2prx.a" "$PS3DK/ppu/lib/liblv2.a"; do
    test -f "$path" || { echo "Missing PS3DK dependency: $path" >&2; exit 1; }
done

# The project uses Cell SDK syscall spellings; PS3DK supplies the equivalent
# inline assembly and return_to_user_prog in sys/lv2_syscall.h.
mkdir -p "$out/include/sys"
{
    echo '#ifndef DS45_PS3DK_SYSCALL_H'
    echo '#define DS45_PS3DK_SYSCALL_H'
    echo '#include <sys/lv2_syscall.h>'
    for n in {0..8}; do echo "#define system_call_$n lv2syscall$n"; done
    echo '#endif'
} > "$out/include/sys/syscall.h"

sources=(libc util hook config ds4 dualsense sticks padldd usb passthru
         paired_store paired_store_fs native diag main)
objects=()
"$cc" --version > "$out/compiler.txt"
for source in "${sources[@]}"; do
    object="$out/$source.o"
    "$cc" -Os -std=gnu99 -Wall -Wno-unused-parameter -fno-builtin \
        -ffunction-sections -fdata-sections -I"$PS3DK/ppu/include" \
        -I"$out/include" -include "$out/include/sys/syscall.h" \
        -c "$root/src/$source.c" -o "$object"
    objects+=("$object")
done
"$cc" -mprx -nodefaultlibs -L"$PS3DK/ppu/lib" \
    -Wl,--gc-sections,-Map,"$out/plugin.map" -o "$out/ds45pad.prx" \
    "${objects[@]}" -llv2prx -llv2 -lusbd_stub -lio_stub -lsys_fs_stub \
    -llv2_stub -lgcc
"$checker" check "$out/ds45pad.prx" | tee "$out/prx-check.txt"

# This existing open-source packager supports the VSH padding convention.
# PS3DK's bundled make_sprx has a different interface and is not substituted.
if [[ -n "${DS45_VSH_PACKAGER:-}" ]]; then
    "$DS45_VSH_PACKAGER" "$out/ds45pad.prx" \
        "$out/ds45pad_vsh.ps3dk-candidate.sprx" --pad
fi
echo "Candidate only: $out (not installed or hardware-tested)"
