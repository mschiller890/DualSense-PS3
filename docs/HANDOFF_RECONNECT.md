# Maintenance handoff — working Native v2

Updated 2026-12-22. **Reconnect is no longer an open reported bug.** The user
confirmed that v2 reconnects and boots without the previous black-screen hang.
Read [RELEASE_V2.md](RELEASE_V2.md) for executable identity and validation limits.
This replaces the older unresolved-reconnect handoff; do not follow its
speculative patch plan or re-ask already answered diagnostics without a new
regression.

## Workspace and operating constraints

Working directory: `/home/myslici-podlozka/Downloads/PS3-Dualsense-main`.
The maintained fork is https://github.com/mschiller890/DualSense-PS3.
The owner authorized publication to that fork, superseding the earlier local-only
restriction. Do not create pull requests or push upstream. Use English.
Preserve the working native design: one controller on port 1, physical PS,
motion, rumble, battery, USB pairing/charging/handover. No virtual pad, port 7,
button combination or native-to-legacy fallback. Do not import upstream
v3.1.6 PS2-only changes or rebuild everything from scratch.

Console actions need authorization for their particular scope. Reading logs
is not permission to change files or reboot. The working console's last
confirmed address is `10.0.0.76`; query the user if it changes rather than
assuming a stale mount is live. Earlier `.75` captures are historical.

## Tested platform and current result

- CECH-2504B, 320 GB HDD, Evilnat 4.93 CEX.
- Cobra 8.5 Release, syscall 8 available, webMAN MOD 1.47.48, mmCM.
- Standard DualSense `054C:0CE6`.
- Three newest recorded plugin starts reached `native_loop`; latest start
  had `ds5p_known=1`. Installed files matched v2.
- User confirmation: "Reconnect works, no YLOD!" Record this as successful
  reconnect and absence of the software boot hang in that test, not a
  diagnosed hardware fault or a long-term stability guarantee.

Before v2, both menu-based controller-off and held-PS shutdown reproduced a
roughly two-second blink/shutdown on reconnect, including after a brief PS tap.
Fresh pairing worked, then disconnect reproduced the fault. Reboot helped
when the controller powered the console on. These questions are answered;
USB-only recovery and exhaustive later scenarios were not separately verified.

## Current files and identity

The three runtime hashes and exact sizes are in [release notes](RELEASE_V2.md)
and `ps3_ready/SHA256SUMS`. Source/deployment copies must remain identical.
The VSH SPRX was not rebuilt for v2; its internal version string remains
`1.0.1-ps-usb-candidate`. Candidate-v1 downloads are withdrawn. Candidate-v2
archive names remain compatibility aliases for current v2 bytes.

Key code:

| File | Responsibility |
|---|---|
| `src/native.c` | Payload loading, PS state, paired-address persistence |
| `src/kernel/ds5k.c` | Native reports/ioctl/read, output, cached transport state |
| `src/kernel/ds5p.c` | Pairing, restore, attach, handover and wake |
| `src/kernel/pstart.S` | Pairing and attach thunks/stub offsets |
| `src/kernel/ds5k.h` | Exact shared layouts and verified firmware constants |
| `src/kernel/kcommon.h` | Kernel calls/access helpers, transport byte definition |

## Verified defect and retained hardening

The old mutex-lock descriptor `DS5K_OPD_LOCK=0x512410` was incorrect for the
supplied 4.93 ELF. The actual descriptor is `0x304CC0`, with code
`0x80000000000135CC`, TOC `0x800000000034FBB0`, environment zero.
Both `put_record()` and USB pairing registration call it. Host mocks had not
verified absolute firmware call addresses; `tools/verify_kernel_firmware.py`
now checks all 26 OPDs and rejects the original header.

Other v2 changes guard absent transports/null buses, reset stale USB state
when object/ID pairs are reused for Bluetooth, classify long report 1 using
actual transport, and schedule initial record restore on the timer. The
combined build succeeded; individual effects were not isolated on the console.
Do not add speculative key-state preservation or weaken pairing behavior.

## Fixed payload layout

| Item | Value |
|---|---:|
| Both payload file sizes | `0x2000` / 8192 bytes |
| ds5k code size / context | `0x18B4` / `0x1C00` |
| ds5p code size / template | `0x189C` / `0x1900` |
| ds5p template size / context | `0x26E` / `0x1B80` |
| `DS5P_NFIX` | 60 (`n_fix` offset) |
| `known[]` in ds5p image | context `+0x40` = image `+0x1BC0` |
| Known-controller capacity | 8 |

Payloads cannot depend on their own TOC/data; `r2` is the kernel TOC. The
SPRX loader expects these offsets. Layout changes require separate plugin
build/package/relocation verification. No such change was made for v2.

## Existing analysis assets

Use existing decrypted images; do not assume `/tmp` persists:

- `/tmp/opencode/lv2_493.elf`: SHA-256
  `d7f9d4de3683a18bafb9669b10413cb5580bd38f1045b1021b98bdcf625d6121`.
- `/tmp/opencode/vsh_493.elf`: SHA-256
  `54f6216dd498da243132377b830fa17c74cbe564ec8b8ebd40c0a2b071a525fa`.
- Existing helpers: `ppcdis.py`, `vshdis.py`, `callers.py`, `vshcallers.py`.
  Direct `b/bl` caller scans do not establish absence of indirect callers.
- Durable snapshot: `docs/RECONNECT_493_EVIDENCE.txt`.
- Corrected findings: [RECONNECT_493_FOLLOWUP.md](RECONNECT_493_FOLLOWUP.md).

LV2 kernel base is `0x8000000000000000`, TOC offset `0x34FBB0`; seg0 file
offset `0x10000` maps to the base. VSH seg0 file offset 0 maps to VA `0x10000`;
seg1 file offset `0x6B0000` maps to `0x6C0000`; VSH OPD TOC is `0x6F5558`.
All offsets must be checked against the exact image before reuse.

The retained SPRX has extended LOAD0, shifted LOAD1 at file `0xAD50` /
VA `0xAC60`, TOC base `0x131B0` and relocation offset/size `0xB760`/`0x3D50`.
These are existing binary-patch constraints, not a recipe to rebuild it with
the available generic compiler. Preserve the verified signed binary.

## Verification and release maintenance

Use [BUILD.md](BUILD.md). Required commands from the workspace root:

```sh
sh tests/run_host_tests.sh
python3 tests/test_reconnect_dump.py
make -C src/kernel PREFIX=powerpc64-linux-gnu- all
make -C src/kernel firmware-check LV2_ELF=/tmp/opencode/lv2_493.elf
```

Also verify code/template/context boundaries, zero-filled contexts, branch
and stub targets, and source/package equality before an actual binary change.
`tests/run_bt_native.ps1` is stale; use the shell runner. The existing Makefile
section check now supports mawk. A docs-only update does not rebuild binaries.

Keep private dumps, keys and `ds5_paired.bin` local. Read-only state comparison
is available through `tools/reconnect_493_dump.py`; share only its sanitized
JSON if a future regression requires it. Do not collect memory dumps merely
because ordinary log evidence is sufficient.

## Recovery and next work

A FAT32 USB with an empty root `boot_plugins.txt` recovered this console.
Preserve the internal list and put ds45pad after webMAN. Boot logs append at
`/dev_hdd0/tmp/ds45pad_boot.txt`; `native_loop` is loader progress, not a test
of every controller function. `DIAG` stays zero. The game SPRX is not required.

No new fix is required by the current report. Preserve v2 and expand only the
runtime scenarios the user wants checked. A future regression should start
with current hashes, newest boot block and exact reproduction, not the
superseded link-key hypothesis. Pre-rewrite documents are preserved locally
under `build/docs-before-native-v2/` for historical reference only.
