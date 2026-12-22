# Reconnect findings and resolution — Native v2

Updated 2026-12-22. The user confirmed reconnect and boot without the earlier
hang on v2. This page retains corrected static findings; it is no longer an
instruction to investigate an open reported reconnect bug. See
[release notes](RELEASE_V2.md) and [maintenance handoff](HANDOFF_RECONNECT.md).

## Runtime result and change

Before v2, menu-based controller-off and held-PS shutdown both led to a brief
blink then failed reconnect; a short PS tap also failed. Fresh pairing worked.
The user later confirmed working reconnect on the combined v2 build.

The verified absolute-address defect was the mutex-lock descriptor:
`0x512410` was replaced by `0x304CC0 -> FUN_135CC`, TOC `0x34FBB0`.
Transport-null guards, transport-aware cache reset and deferred first record
restore remain in the build. No individual-change hardware A/B test was done.

## Corrected VSH interface findings

`0x44C10C`, exported as xsetting NID `0x69C19C7F`, returns the function table
at `0x6C9E30`, not a C++ object requiring `this`.

- `+0x10 -> 0x44C140 -> 0x44DB14 -> 0x46F3F4(1)` enumerates saved groups.
- `+0x14 -> 0x44C118 -> 0x45136C -> 0x46F3F4(0)` clears global `0x739264`.
- The enumerating path calls `0x46F294 -> 0x48DEEC -> 0x4901B8`, which issues
  operation **`0x0C`**, not `0x0E`, at `0x49033C`.
- LV2 `FUN_F52A4` constructs the operation using `FUN_F79D4`. Vtable
  `0x3576F8` slot `+0x10`, OPD `0x31CD08`, resolves to `FUN_F7FB4`; that
  calls `FUN_1119F8(addr, 1)` for disconnect/cleanup.
- The actual synchronous operation `0x0E` path is
  `0x48DE04 -> 0x4900FC -> sc at 0x4901AC`. The identified direct VSH
  callers `0x46EC4C`/`0x46EC78` explicitly pass type 1.

`0x46CC54`, exported as xsetting NID `0x5FB90B89`, returns **`0x6CA188`**.
The two preceding entries at `0x6CA180` belong to a synchronization wrapper.
Embedded/static mutex wrappers must not be mistaken for the adjacent exported
Bluetooth function table. Actual exported offsets are eight bytes smaller
than offsets previously measured from `0x6CA180`.

## Database and disconnect findings

The active 32-entry table is pointed to directly by TOC `0x34D3E8` at
`0x40D910`; entries are 32 bytes. Do not add `0x3E0` to that pointer.
TOC `0x34CA18 -> 0x40B5E0` is the separate settings manager. The database is
TOC `0x34CA20 -> 0x40B788`, with HID records at `+0x28` and stored keys at
`+0x50`.

`FUN_F0AE4` type 2 clears active flags, then restores from DB `+0x50` if a key
exists. That conditional behavior did not prove the reported fault used this
path. Type 1 first ORs `0x200` and also attempts the DB lookup.
`FUN_F0A28` (operation `0x12`) writes DB `+0x50` through `FUN_F9170`, as does
successful USB pairing through `FUN_F0708`. VSH boot routine `0x46FCCC`
restores saved entries via operation `0x12` when their saved key-present flag
is set. The earlier boot-only missing-key theory was not established.

The concrete gamepad Turn Off Controller path is ioctl 6 at `0xDE25C`, then
`FUN_FCB88(device[0x67], 0)`, `FUN_F16E0(..., 0)`, and
`FUN_1119F8(addr, 1)`. It does not directly clear the active key table.
Normal Disconnection Complete at `0x10BAE8` sets connection-state bit 4.
`FUN_1119F8` directly sends cancel/disconnect commands `0x0408`/`0x0406`,
not HCI `0x0C12`. The explicit `0x0C12` send found at `0x10BDB4` is in a
Command Complete initialization chain. Transitive/indirect paths were not
exhaustively ruled out.

`FUN_F98B4` can remove a HID-record list node on capacity eviction at
`0xF9A34..0xF9A5C`; this is not evidence that ordinary disconnect deletes it.
No authentication bypass or key-preservation interception was added to v2.

## Evidence and tools

- [Console log review](CONSOLE_LOG_REVIEW.md) separates old hangs from v2 starts.
- [Static evidence](RECONNECT_493_EVIDENCE.txt) contains selected disassembly
  from the existing 4.93 images, not live console key material.
- `tools/verify_kernel_firmware.py` verifies all 26 call descriptors.
- `tools/reconnect_493_snapshot.py` reproduces the static snapshot using the
  existing decrypted ELF files under `/tmp/opencode` (Capstone required).
- `tools/reconnect_493_dump.py` reads local live-memory captures and emits
  sanitized state summaries if a regression needs deeper observation.

See [diagnostics](DIAGNOSTICO.md) for using the dump reader. No new capture is
required while the reported controller behavior is working.
