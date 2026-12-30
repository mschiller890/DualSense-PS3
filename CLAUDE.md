# Project working instructions — DS45Pad / PS3 DualSense

## Scope and communication

- Use English and keep user-facing replies concise.
- Publish only when requested. Do not create commits, pull requests or pushes
  unless explicitly asked. Keep all work local/uncommitted by default.
- Do not modify the sibling `/controllerstuff/xbox2ps3` project unless asked;
  the PS3 repo only consumes its protocol/mapping/rumble sources in host tests.
- Do not credit external feature sources until the user says so.
- Never claim runtime success from host tests. Record console tests and log
  evidence separately, with remaining coverage limits.
- Console uploads, boot-list edits, LED changes and reboots are distinct
  actions. Obtain authorization for console changes; never infer permission
  to reboot from permission to inspect logs or upload a file.
- Do not run proprietary SDK executables. The user runs any needed plugin
  build environment.

## Current baseline

The tree contains the merged multi-controller implementation: DualSense,
DualSense Edge and DualShock 4 on the 4.84 CEX kernel payloads (`ds5k`, `ds5p`,
`ds4k`, `ds4p`), the PS2 emulator installer (`ps2_netemu/` + `nex.bin`), and
the Xbox-to-PS3 ESP32 bridge hooks guarded by `DS5K_BRIDGE_BDADDR`.

## Files and invariants

- VSH plugin: `src/ds45pad_vsh.sprx` and its identical packaged copy in
  `ps3_ready/plugins/ds45pad/`.
- Release payloads: `src/kernel/{ds5k,ds5p,ds4k,ds4p}.bin`, each 8192 bytes,
  copied identically to `ps3_ready/plugins/ds45pad/`. Standard release payloads
  are prebuilt and must keep working.
- Limits: `ds5k` code below `0x19F0`; `ds5p` below template at `0x1B80`;
  `ds4k` below `0x1800`; `ds4p` below template at `0x1B30`. `nex` links at
  `0x2D0000` (`nex.ld`).
- Bridge build is separate: `make -C src/kernel PREFIX=powerpc64-linux-gnu-
  BRIDGE_BDADDR=0xC0CDD68D8F4EULL bridge` creates `src/kernel/ds5k-bridge.bin`
  with `-Os`; bridge code is guarded by `#if DS5K_BRIDGE_BDADDR` and must not
  affect standard builds. It is address-specific and must not replace standard
  release binaries in `ps3_ready/`.
- `src/kernel/payload.ld` folds `.sfpr` into `.text`; `tools/verify_kernel_payload.py`
  verifies executable sections and padded output. Keep both.
- Keep the 4.84 kernel OPD/table addresses in `ds5k.h` consistent with the
  packaged payloads.
- Config defaults live in `ps3_ready/plugins/ds45pad/ds45pad.txt`; `DIAG = 0`.
- `tools/fnmatch.py` from research was renamed `tools/lv2_fnmatch.py` so it
  does not shadow Python's stdlib `fnmatch`.

## Build and verification

From the workspace root:

```sh
sh tests/run_host_tests.sh
make -C src/kernel PREFIX=powerpc64-linux-gnu- all
make -C src/kernel PREFIX=powerpc64-linux-gnu- \
    BRIDGE_BDADDR=0xC0CDD68D8F4EULL bridge
```

`make bridge` requires `BRIDGE_BDADDR`; use the user's bridge address. The host
runner needs sibling `../xbox2ps3/main/` sources for bridge regressions.
`make -C src/kernel firmware-check LV2_ELF=...` requires an exact decrypted 4.84
LV2 ELF and is separate from host tests. Do not distribute firmware images,
private dumps, keys or paired-controller files.

## Console operation and recovery

Plugin files live in `/dev_hdd0/plugins/ds45pad/`. Append the ds45pad VSH path
after webMAN in `/dev_hdd0/boot_plugins.txt`; preserve the rest of the list and
keep a verified backup. PS2 game support uses `ps2_netemu/install_ps2_netemu.bat`.

Boot log: `/dev_hdd0/tmp/ds45pad_boot.txt`. A FAT32 USB with an empty root
`boot_plugins.txt` bypasses plugin loading for recovery. Do not claim a
boot-list change or reboot occurred without explicit authorization.
