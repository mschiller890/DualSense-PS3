# Paired-address persistence hardening

Status: **source implemented and host-tested; separate PS3DK SPRX candidate
built and statically checked, not installed on the PS3.** Updated 2026-12-29. Existing release/deployment binaries
are unchanged. This protects the plugin's address metadata; it is not a proven
fix for the earlier Bluetooth bond failure, which recovered after fresh pairing.

## Files and compatibility

All paths are under `/dev_hdd0/plugins/ds45pad/`:

| File | Purpose |
|---|---|
| `ds5_paired.bin` | Primary address list, same format as the existing plugin |
| `ds5_paired.bin.bak` | Checked backup / previous committed list |
| `ds5_paired.bin.tmp` | Uncommitted candidate; never loaded during recovery |
| `ds5_paired.bin.bak.tmp` | Backup staging during first-save/recovery bootstrap |

A list contains 1–8 big-endian unsigned 64-bit values. Each value holds a
nonzero 48-bit Bluetooth address, with the upper 16 bits zero. Broadcast
`FF:FF:FF:FF:FF:FF` and duplicate addresses are rejected. File length must be
exactly 8–64 bytes and divisible by eight. The loader reads an extra byte so an
oversized file cannot masquerade as a valid prefix. Failed/partial reads and
failed closes are not treated as valid data. No Bluetooth keys are stored here.

## Loading and saving

The primary is authoritative when valid. If it is absent or structurally
invalid, a valid backup is used and repair is scheduled on the normal poll
thread. A valid primary without a valid backup also schedules backup creation.
An I/O error reading the primary is not proof of corruption: loading/saving
fails closed instead of rolling it back to an older backup.

Saving first writes the complete list to `.tmp`, handling short writes and
rejecting zero progress. It checks `cellFsFsync`, close and exact read-back
before rotating anything. A valid primary is renamed to `.bak`, then the
candidate is renamed to the primary and read back again. Existing destinations
are removed only while another validated list remains available. Rename does
not need to overwrite a destination. During the primary-name gap the loader
can recover from `.bak`; this is a recoverable multi-step transaction, not one
atomic replacement covering all files. If no good backup exists at first save,
a verified `.bak.tmp` is promoted before the primary candidate.

Temporary files are never recovery sources: a partial write aligned to eight
bytes could otherwise look complete. The last valid backup is retained when
repairing a malformed/missing primary. Boot-time recovery reads are separate
from repairs; repairs happen in the regular VSH polling thread.

Before each save the native code snapshots/validates newly published kernel
addresses and re-reads the disk baseline, so a stale RAM list does not overwrite
a newer valid primary. Newest addresses are kept last, duplicates move to the
end, and capacity remains eight. The processed-pairing count advances only
after successful storage. Failure retries wait 100 polls (about one second at
the default 10 ms rate); repeated identical errors do not flood the boot log.

New boot markers include `ds5p_store_RECOVERED`, `ds5p_store_BACKUP_NEEDED`,
`ds5p_store_INVALID`, `ds5p_store_READ_FAILED`, `ds5p_store_INVALID_ADDRESS`,
`ds5p_store_INVALID_COUNT`, and `ds5p_store_SAVE_FAILED` with a stage code.
Those markers are not present in the unchanged distributed SPRX.

## Validation and limits

`sh tests/run_host_tests.sh` runs the new core and real native loader/save code
with a substituted CellFS/kernel boundary. Coverage includes 250 injected I/O
failure/interruption cases, partial/zero-progress writes, short reads, sync/
close/verification/rename failures, invalid and oversized files, backup repair,
first-save backup creation, full capacity, LRU/deduplication, delayed retries,
invalid kernel data and stale RAM baselines. The fake filesystem refuses
rename-overwrite and rejects promoting unsynced candidates; simulated restart
discards dirty uncommitted files. Address/UndefinedBehavior Sanitizers also run
on both new test programs during validation.

These are software failure models, not real PS3 power-cut tests. File-data
fsync/read-back does not prove directory-metadata durability or protection from
HDD/controller/filesystem failure. The legacy format has no checksum: a
valid-looking bit flip or an older aligned truncation cannot always be detected.
No automatic stale-address deletion is added, because an absent controller does
not prove its pairing is obsolete. No pairing reset or key recovery is attempted.

## Building the actual plugin

`paired_store.c` and `paired_store_fs.c` are added to VSH source lists in
`src/Makefile`, `src/build.sh`, `src/build.ps1` and the historical Wine helper.
They are excluded from the game build. The CellFS adapter adds fsync, rename
and unlink calls, so import/stub resolution and module packaging need checking
in a configured VSH build environment. The local host stubs are test doubles,
not an SDK or evidence of VSH ABI compatibility.

The separate open-source PS3DK environment now builds and packages a candidate;
`prx-gen check` passes. It remains outside release/deployment directories. Do
not copy the existing SPRX and call it the hardened version. The new compiler
and runtime require review against the existing binary-patched plugin and
hardware validation before replacing both SPRX copies and release hashes.
Do not reuse old fixed-offset binary patches blindly. See [BUILD.md](BUILD.md).
Kernel payloads, the 8 KB limits and shared loader/context layouts are unchanged;
this feature does not need new kernel payloads. Runtime tests still need USB
pairing, reboot restoration, backup recovery and ordinary controller operation.
