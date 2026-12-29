# Project working instructions — Native v2

## Scope and communication

- Use English and keep user-facing replies concise.
- Publish only to `https://github.com/mschiller890/DualSense-PS3` when requested.
  Do not create pull requests or push to upstream repositories. Use the local
  Git identity `mschiller890 <mschiller890@gmail.com>`.
  Do not import upstream PS2-only changes or rebuild the project from scratch.
- Preserve the working v2 binaries unless a concrete change is requested.
  Documentation changes must not change executable behavior.
- Do not run proprietary SDK executables. The user may run their own
  appropriately configured plugin build environment.
- Console uploads, boot-list edits, LED changes and reboots are distinct
  actions. Obtain authorization for console changes; never infer permission
  to reboot from permission to inspect logs or upload a file.
- Never claim runtime success from host tests. Record user test results and
  log evidence separately, with remaining coverage limits.

## Current baseline

Read `docs/RELEASE_V2.md` and `docs/HANDOFF_RECONNECT.md` first.
The standard DualSense works in native mode on CECH-2504B / Evilnat 4.93 CEX,
Cobra 8.5 Release, webMAN MOD 1.47.48 and mmCM. The user confirmed reconnect
and boot without the earlier hang after installing v2. Earlier 4.84/Rebug,
German-language, virtual-pad and game-plugin instructions are superseded.

Current console address is `192.168.0.20` over direct Ethernet to laptop
`192.168.0.10/24`. Wi-Fi previously used `10.0.0.130` through `.132`; those
addresses are historical. Reconnect is open again as of 2026-12-28; read the
updated handoff before relying on the earlier v2 success. The two authorized
A/B restarts are complete; the bridge payload is restored.
No network connection is required for local builds or documentation work.

## Files and invariants

- VSH plugin: `src/ds45pad_vsh.sprx` and its identical packaged copy.
- Payloads: `src/kernel/ds5k.bin`, `src/kernel/ds5p.bin`, and identical copies
  under `ps3_ready/plugins/ds45pad/`.
- Each payload is exactly 8192 bytes. ds5k code stays below `0x1C00`.
  ds5p code stays below its template at `0x1900`; context stays at `0x1B80`.
- Do not change context offsets or structure layout without updating and
  verifying the plugin loader. v2 required no SPRX change.
- The correct 4.93 lock OPD is `0x304CC0`, not the withdrawn `0x512410`.
- Keep `MODE = NATIVE`, `DIAG = 0`, `INSERT_INTO_GAME = 0`,
  `ALLOW_INSERT_COMBO = 0`, `BT_PS_COMBO = NONE`, and `MAX_PADS = 1`.
  Native mode must not fall back to a virtual pad.

## Build and verification

From the workspace root:

```sh
sh tests/run_host_tests.sh
python3 tests/test_reconnect_dump.py
make -C src/kernel PREFIX=powerpc64-linux-gnu- all
make -C src/kernel firmware-check LV2_ELF=/tmp/opencode/lv2_493.elf
```

The firmware check requires the existing decrypted 4.93 ELF; do not silently
skip it and claim firmware verification. `/tmp` is temporary. Do not distribute
firmware images, private dumps, keys, or the user's paired-controller file.
Detailed build limitations and packaging checks are in `docs/BUILD.md`.
The stale `tests/run_bt_native.ps1` is not the supported host-test entry point.

## Console operation and recovery

Native files live in `/dev_hdd0/plugins/ds45pad/`. Append the ds45pad VSH path
after the existing webMAN entry in `/dev_hdd0/boot_plugins.txt`; preserve the
rest of the list and keep a verified backup. No game-process plugin is needed.

The boot log is `/dev_hdd0/tmp/ds45pad_boot.txt`. It appends across boots;
inspect the latest `start` block. `native_loop` confirms loader progress, not
controller reconnection. Keep optional input diagnostics off.

A FAT32 USB with an empty root `boot_plugins.txt` bypassed the hang on this
console. If FTP is unreachable during a freeze, say remote recovery did not
succeed and use that recovery path; do not claim a boot-list change occurred.
The confirmed fault was a software boot hang, not a diagnosed hardware YLOD.
