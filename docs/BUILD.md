# Building DS45Pad

## Kernel payloads

The raw PowerPC64 payloads (`ds5k`, `ds5p`, `ds4k`, `ds4p`) and `nex` build
with a PowerPC64 GCC toolchain such as `powerpc64-linux-gnu-` or PSL1GHT
`ppu-`, Python 3, and binutils:

```sh
make -C src/kernel PREFIX=powerpc64-linux-gnu- all
make -C src/kernel PREFIX=powerpc64-linux-gnu- check
```

`make all` builds `ds5k.bin`, `ds5p.bin`, `ds4k.bin`, `ds4p.bin` and
`nex.bin`. Each payload is 8192 bytes except `nex.bin`; context/template
limits are in `src/kernel/ds5k.h`:

- `ds5k`: code below `DS5K_CTX_OFF` (`0x19F0`)
- `ds5p`: code below `DS5P_TPL_OFF` (`0x1B80`), template there, context `0x1DF0`
- `ds4k`: code below `DS4K_CTX_OFF` (`0x1800`)
- `ds4p`: code below `DS4P_TPL_OFF` (`0x1B30`), template there, context `0x1DA0`

Packaging runs `tools/verify_kernel_payload.py` before extraction and after
padding. All allocated executable sections must be inside `.text`; GCC's
`.sfpr` register-save/restore helpers are folded into `.text` by
`src/kernel/payload.ld`. Raw and padded output must match the complete ELF
`.text`. The check also rejects non-empty `.rodata`/`.toc`/`.got`/`.data`/
`.bss` and TOC (`r2`) use.

The standard release payloads are prebuilt and copied byte-identically between
`src/kernel/` and `ps3_ready/plugins/ds45pad/`. Standard `-O2` builds may be
larger than the 4.84 context limit with newer GCC; use the packaged release
binaries unless deliberately updating them with a size check.

### Bridge variant

The Xbox-to-PS3 ESP32 bridge payload is a separate address-specific build:

```sh
make -C src/kernel PREFIX=powerpc64-linux-gnu- \
    BRIDGE_BDADDR=0xC0CDD68D8F4EULL bridge
```

It uses `-Os`, writes `src/kernel/ds5k-bridge.bin` without overwriting the
standard payloads, and runs the same packaging/size checks. Omitting
`BRIDGE_BDADDR` keeps bridge code compiled out. See
[`ESP32_PS_BUTTON.md`](ESP32_PS_BUTTON.md).

### Firmware check

`make -C src/kernel firmware-check LV2_ELF=/path/to/lv2.elf` checks the
hard-coded kernel OPDs/TOCs against the exact decrypted LV2 image. Firmware
images are not distributed; do not claim this check passed without the file.

## VSH plugin

Building `src/ds45pad_vsh.sprx` requires the proprietary Sony Cell SDK PPU
toolchain (`ppu-lv2-gcc`) and `scetool`. See the comments in `src/Makefile`,
`src/build.sh` and `src/build.ps1`. The working prebuilt SPRX is kept in
`src/ds45pad_vsh.sprx` and `ps3_ready/plugins/ds45pad/ds45pad_vsh.sprx`;
a generic PowerPC64 compiler cannot reproduce the PRX build.

## Host checks

```sh
sh tests/run_host_tests.sh
```

This runs the payload packaging unit tests and the real kernel bridge C code
against host memory/calls with the ESP32 protocol/mapping/rumble sources.
It requires sibling `../xbox2ps3/main/` sources. Host tests do not replace
console validation.
