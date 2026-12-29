# Host checks for Native v2

From the workspace root:

```sh
sh tests/run_host_tests.sh
python3 tests/test_reconnect_dump.py
```

The shell runner compiles real configuration, legacy guard and payload C
against host-side substitutions. It covers native defaults, forbidden legacy
fallbacks/combos, transport reuse/disappearance and deferred record-restore
behavior. The kernel tests also passed host sanitizers during v2 verification.
The Python suite uses synthetic memory images to check the local dump reader,
including absent state, malformed lists, counters and output redaction.

These are not console tests. The original bad mutex OPD passed host mocks,
so firmware addresses need the separate check:

```sh
make -C src/kernel firmware-check LV2_ELF=/tmp/opencode/lv2_493.elf
```

That command requires the existing exact decrypted 4.93 ELF. No firmware or
private controller data is distributed with the tests. The older
`run_bt_native.ps1` is stale and is not the supported test runner.
Current runtime results are recorded in `docs/RELEASE_V2.md`.

The shell runner also executes `test_kernel_packaging.py`. It checks rejection
of orphan `.sfpr` and unknown executable sections, mismatched raw/packed code,
context overflow and truncated ELF files. Real cross-builds run the same guard
before extraction and after padding. Host C tests alone cannot detect missing
linked PowerPC helper instructions, as seen in the withdrawn rumble candidate.

The kernel suite also feeds the bridge's real generic report builder into the
PS-button hook. It checks Guide press/hold/release, unchanged report forwarding,
wrong addresses/transports/IDs/lengths, native Sony report rejection, and no
DualSense output for the bridge. See [the candidate guide](../docs/ESP32_PS_BUTTON.md).

The bridge battery regression also exercises the actual BLE-percent mapper and
ESP32 generic report builder through the PS3 report hook and ioctl-4 reply.
It checks every valid DS3 battery code, malformed/failed reports, menu capability
reporting, wrong addresses/transports, disabled extensions, new HID IDs and
DualSense object reuse. The native DualSense battery conversion is retained.
The PS3-side candidate uses the existing slot/context ABI and requires a separate
console test after installation and restart.


Paired-address persistence adds `test_paired_store.c` (250 injected operation
failure/interruption cases) and `test_native_persistence.c` (actual native
loader/save code with CellFS/kernel substitutions). They check validated backup
recovery, initial backup creation, fsync/read-back/rename ordering, short and
failed I/O, retry acknowledgement, full capacity/LRU and a stale RAM baseline.
No test uses real controller addresses, keys or proprietary SDK headers.

These two checks can run independently of the adjacent Xbox bridge checkout:

```sh
cc -std=c99 -O2 -Wall -Wextra -Werror -fno-builtin -I tests/stubs \
  tests/test_paired_store.c src/paired_store.c -o /tmp/test_paired_store
/tmp/test_paired_store
cc -std=c99 -O2 -Wall -Wextra -Werror -fno-builtin -I tests/stubs \
  tests/test_native_persistence.c src/paired_store.c src/paired_store_fs.c \
  -o /tmp/test_native_persistence
/tmp/test_native_persistence
```

The full shell runner also needs the existing sibling `../xbox2ps3` sources
for its bridge regressions. Host CellFS/syscall headers are test boundaries,
not a replacement build environment. See
[persistence limits and build status](../docs/PAIRED_STORE_HARDENING.md).
