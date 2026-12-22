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
