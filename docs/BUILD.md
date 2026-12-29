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
do not directly match this plugin. A separate compatible open-source build
installation is now available; see the candidate workflow below.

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

## Paired-address store candidate (pending hardware validation)

[Persistence hardening](PAIRED_STORE_HARDENING.md) adds two VSH-only source
modules and CellFS calls. Its host tests pass, but the currently packaged SPRX
does not include the change. A separate PS3DK candidate now compiles, passes
`prx-gen check`, and packages with the existing open-source VSH packager.
No release replacement or console installation is claimed.
Use the configured plugin build/package workflow and validate its new imports
and module layout before deployment. Payload files/layouts remain unchanged.


## Separate open-source PS3DK candidate workflow

Installed locally on 2026-12-29, without replacing `~/ps3dev`:

```sh
source /home/myslici-podlozka/ps3dk-v0.39.0/env.sh
DS45_VSH_PACKAGER=/home/myslici-podlozka/ps3dev/bin/make_sprx \
  bash tools/build_ps3dk_candidate.sh
```

This uses PS3DK v0.39.0 PPU GCC 16.1.0, its ILP32/compact-OPD ABI,
independent Cell-style headers, native PRX runtime and generated import
archives. The upstream source, Linux host tools and PPU compiler archives
were verified against their GitHub release SHA-256 digests before extraction.
The pinned PSL1GHT header dependency is commit
`f649a08fd536a9e27c08c7db2d93a2d7ee4c3bbe`, with PS3DK's patch series
applied without fuzz; SDK headers are installed over those base headers.
Native runtime and `sdk/liblv2` were built locally. Only the four needed
import archives were generated: sys_fs, io, usbd and lv2. This is a plugin
build environment, not an installation of every SDK/SPU library.

The build script generates a syscall-name compatibility header, uses the
SDK's real inline assembly, and omits the old SDK 192 pad compatibility
header because PS3DK already declares the extended pad API. It writes only
under `build/`, uses an explicit object list and runs `prx-gen check` before
optional packaging. `DS45_VSH_PACKAGER` must name the existing open-source
packager that implements `--pad`; the new SDK's different packaging interface
is not silently substituted. No proprietary SDK executable is used.

Static checks cover PRX segments, module identity, relocation records and
import/export structure. The candidate imports cellUsbd, sysPrxForUser,
sys_fs and sys_io, including a sysPrxForUser version-variable import used
by the SDK runtime. Full import availability, runtime behavior and equivalence
to the existing binary-patched plugin remain hardware/review gates. An output
that passes the checker is not a verified replacement for the release SPRX.
The kernel payloads are not rebuilt by this workflow. Do not copy this candidate
into release/deployment directories or install it merely because it compiles.
