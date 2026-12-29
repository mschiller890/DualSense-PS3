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

The full shell runner needs the sibling `../xbox2ps3` sources for its bridge
regressions. The executable-section packaging guard remains enabled.
