# Build and verify Native v2

Installation uses the supplied binaries; building is only necessary for a
source change. Payload building and VSH SPRX building are separate workflows.

## Available local payload toolchain

The available `powerpc64-linux-gnu-gcc` and binutils reproduced both previous
payloads byte-for-byte before edits. The project Makefile also accepts a
PSL1GHT-style `ppu-` prefix in another configured environment. Python 3 and a
host C compiler are needed for packaging/checks and host regressions.

From the workspace root:

```sh
sh tests/run_host_tests.sh
python3 tests/test_reconnect_dump.py
make -C src/kernel PREFIX=powerpc64-linux-gnu- all
make -C src/kernel firmware-check LV2_ELF=/tmp/opencode/lv2_493.elf
```

The firmware check reads the existing decrypted 4.93 ELF and checks its SHA-256
identity plus all 26 OPD descriptors and kernel TOCs. That ELF is a local
analysis input, not a distributed dependency. If it is unavailable, state that
the firmware check was not run; a host-test pass cannot replace it.

## Required payload checks

- Both raw binaries must be exactly 8192 bytes.
- ds5k code must stay below `0x1C00`.
- ds5p code must stay below `0x1900`; preserve the `0x26E`-byte template there
  and the context at `0x1B80`.
- No nonempty payload `.rodata`, `.toc`, `.got`, `.data` or `.bss` dependencies.
  `make ... all` includes the section/TOC check and works with mawk.
- Check direct branch targets and stub offsets, initial context zero-fill,
  template bytes, and exact equality of source/deployment binary copies.
- Run the firmware-dependent OPD check after changing hard-coded kernel calls.

For this release, code sizes are `0x18B4` (ds5k) and `0x189C` (ds5p).
Detailed verification is saved locally in
`build/reconnect-candidate/STATIC_VERIFICATION.txt`.

Raw packaging also runs `tools/verify_kernel_payload.py` before extraction
and after padding. All allocated executable sections must be inside `.text`,
and raw/packed bytes must match its complete ELF contents. The linker folds
GCC's `.sfpr` register-save/restore helpers into `.text`; dropping that section
broke the first `-Os` rumble candidate even though host and TOC checks passed.
That archive is withdrawn. The correction stays in `build/rumble-packaging-fix/`
with console boot and gamepad-tester vibration/stop now confirmed on the
user’s setup; see [the bridge notes](ESP32_PS_BUTTON.md). This is not broad
gameplay or standby/reconnect coverage.

After an authorized payload change and successful checks, copy both `.bin`
files from `src/kernel/` to `ps3_ready/plugins/ds45pad/`, update the manifest
and release notes, and rebuild release archives. Reboot the console only when
explicitly authorized; payloads are resident until reboot.

## Existing VSH SPRX

v2 retains `src/ds45pad_vsh.sprx` unchanged, matching its packaged copy. Its
internal banner remains `1.0.1-ps-usb-candidate`. A generic PowerPC64 compiler
can build the raw payloads but is not a configured VSH PRX build environment.
The existing open-source installation at `~/ps3dev` contains GCC 13.2,
PSL1GHT and packaging tools; it was absent from PATH. Its LP64 headers
do not directly match this plugin. The separate experimental PS3DK VSH build
was withdrawn after failing its console boot test.

The source build entry points are `src/build.ps1`, `src/build.sh` and
`src/Makefile`. They require a separately configured plugin environment and
module packaging tools. Do not run proprietary SDK executables as an agent.
Do not claim these source builds reproduce the existing patched SPRX bytes;
they were not used to produce v2's unchanged plugin.

If a future change alters loader/context layout or the SPRX, it needs a
separate compatible plugin build/package verification. Verify module layout,
relocations, TOC mappings and branch targets with the appropriate established
tools before deployment. An `SCE` magic prefix alone is not sufficient proof.

## Runtime validation

The user confirmed v2 reconnect and boot recovery on the documented console.
Host regressions, sanitized host execution, static payload checks and matching
hashes validate different things; none establishes broad hardware support.
Keep runtime tests scoped and record their exact scenarios in release notes.


## Withdrawn experimental VSH

The experimental paired-address persistence VSH failed before XMB on
2026-12-29 despite passing its host and static checks. Its persistence source,
tests and PS3DK candidate build helper have been removed from the maintained
branch at the user's request. Do not install a previously generated candidate.
The failure's precise compiler/runtime cause is unproven.

The console loader was restored and read-back verified against the working
`781af38150cb92e59dfc14abb4d7bb72d0e4c9e5a47f3303071eb3f0d4ccb2c9`
SPRX. The user disabled its boot entry; rollback preserves that choice. The
corrected Xbox rumble payload, its packaging fix and tests remain intact.
No experimental VSH binary was published in the repository.
