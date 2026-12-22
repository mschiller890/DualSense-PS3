# Build quick reference

This English page replaces the older Windows/SDK setup walkthrough. For full
requirements and limitations, read [BUILD.md](BUILD.md).

From the project root, using the available local payload toolchain:

```sh
sh tests/run_host_tests.sh
python3 tests/test_reconnect_dump.py
make -C src/kernel PREFIX=powerpc64-linux-gnu- all
make -C src/kernel firmware-check LV2_ELF=/tmp/opencode/lv2_493.elf
```

Outputs are `src/kernel/ds5k.bin` and `src/kernel/ds5p.bin`, each 8192 bytes.
After a real code change, update identical copies under
`ps3_ready/plugins/ds45pad/` and verify their hashes. A documentation-only
change does not require rebuilding runtime binaries.

The VSH plugin is a separate build. No compatible plugin SDK is installed
here; keep the supplied, verified SPRX for Native v2. Do not use a generic ELF
or a legacy game-plugin build as a substitute.
