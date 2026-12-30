# Host checks

From the workspace root:

```sh
sh tests/run_host_tests.sh
```

The runner executes two checks:

- `test_kernel_packaging.py` exercises `tools/verify_kernel_payload.py`. It
  rejects orphan `.sfpr` and unknown executable sections, mismatched raw/packed
  code, context overflow and truncated ELF files. Real cross-builds run the same
  guard before extraction and after padding.
- `test_bridge.c` compiles the real `src/kernel/ds5k.c` with bridge support
  enabled against host memory/call substitutions and the actual ESP32 generic
  report builder, battery mapper and rumble parser from the sibling
  `../xbox2ps3/main/` sources. It covers Guide press/hold/release, unchanged
  report forwarding, wrong addresses/transports/IDs/lengths, native Sony report
  rejection, every valid DS3 battery code, malformed/failed reports, menu
  capability reporting, object reuse, and 50-byte bridge rumble output/stop.

These are not console tests. The payload still needs a real-address bridge build:

```sh
make -C src/kernel PREFIX=powerpc64-linux-gnu- \
    BRIDGE_BDADDR=0xC0CDD68D8F4EULL bridge
```

The bridge build uses `-Os` and verifies that `.sfpr` helpers are folded into
`.text` and that code fits below `DS5K_CTX_OFF` (`0x19F0`). Omitting
`BRIDGE_BDADDR` leaves standard payloads untouched. The firmware-dependent OPD
check needs a matching decrypted 4.93 LV2 ELF and is separate.

See [the bridge guide](../docs/ESP32_PS_BUTTON.md).
