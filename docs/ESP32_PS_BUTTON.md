# Xbox-to-PS3 ESP32 bridge support

The PS3 kernel payload supports our Xbox-to-PS3 ESP32 Bluetooth bridge, which
appears to the console as a generic `054C:0268` Bluetooth HID gamepad. Support
is compiled in only for one explicitly allowed bridge Bluetooth address and is
disabled in the standard release payloads.

## Scope and matching

The bridge path is guarded by `#if DS5K_BRIDGE_BDADDR`. It accepts only
Bluetooth HID devices with VID/PID `054C:0268`, transport 2 (Bluetooth), an
explicitly compiled bridge address, and a 49-byte report ID 1 carrying the
bridge generic-wire tag `58 42 01` in bytes 26–28. In that format, byte 3
bit 4 is Guide (generic button 13).

The hook updates the system PS state at device offset `0x2F4` after the
original report handler succeeds and flags new data on press/release. Sticks,
ordinary buttons, triggers, report contents and read scheduling remain with
the original handler. Untagged native Sony reports, other addresses and
non-Bluetooth transports pass through untouched. A real DS3 or another ESP32
is not claimed despite sharing VID/PID.

The ESP32 tag occupies opaque vendor bytes. It is emitted only by the generic
pre-F4 builder; the native Sony builder has no tag. This prevents a native
Triangle bit from being interpreted as Guide.

## Battery query support

The ESP32 supplies Xbox battery in report byte 30. The bridge hook caches valid
DS3-format values (`0..5`, `0xEE`, `0xEF`) after successful decoding and answers
the one-byte battery query (`ioctl 4`) for that exact bridge. The ioctl-2
controller-menu capability bit is enabled for it as on the DualSense path.
The cache uses slot storage with a separate `ext = 2` marker; new HID IDs,
transport changes and object reuse as a DualSense do not reuse bridge battery
metadata. Invalid values or failed report decoding cannot replace the cache.
No initial full-charge answer is invented before a report arrives.

## Rumble output

With `DS5K_EN_RUMBLE` enabled, bridge reports with rumble available consume
the kernel motor request and send DS3 output ID 1 as a 50-byte HID interrupt
packet (`A2 01 00 FF <small_on/off> FF <large>`). The ESP32 maps this to Xbox
Bluetooth output ID 3 using acknowledged, bounded, coalesced writes. The
bridge build uses `-Os` to keep code below `DS5K_CTX_OFF` (`0x19F0`) even with
rumble; standard release builds retain their normal flags.

## Build

From the repository root:

```sh
sh tests/run_host_tests.sh
make -C src/kernel PREFIX=powerpc64-linux-gnu- \
    BRIDGE_BDADDR=0xC0CDD68D8F4EULL bridge
```

`make bridge` requires a non-zero `BRIDGE_BDADDR` and writes a separate
`src/kernel/ds5k-bridge.bin` (8192 bytes, code below `0x19F0`); it never
overwrites the standard `src/kernel/ds5k.bin` or `ps3_ready/`. For another
ESP32, rebuild with its address; do not broaden the VID/PID check to every
DS3. Use the existing ESP-IDF workflow in the sibling `xbox2ps3/` repository
for the matching firmware.

The packaging guard folds GCC's `.sfpr` helpers into `.text` via
`src/kernel/payload.ld` and verifies `.text` matches the raw/padded output.
Host C tests cannot detect missing linked PowerPC helpers, so keep this check
enabled. The linker retains the usual RWX-segment and discarded-build-id
warnings.

## Install and test

Copy the bridge `ds5k.bin` over `/dev_hdd0/plugins/ds45pad/ds5k.bin` after
backing up the installed standard payload and keeping recovery access. Keep
the plugin, `ds5p.bin`, `ds4k.bin`, `ds4p.bin`, configuration, pairing files
and boot list unchanged. The plugin loads the payload on the next console
reboot; copying it does not replace the payload already resident in memory.

Test a short Xbox-button press, a hold for the system menu, and release.
Verify ordinary buttons and sticks in-game, battery display in the controller
menu, and vibration start/refresh/stop. Test genuine DS3/DualSense behavior
separately. Do not treat host-test passes as console validation.

## Rollback

Restore the backed-up standard `ds5k.bin` and reboot the PS3.
