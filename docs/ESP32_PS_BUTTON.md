# ESP32 Xbox PS button and battery — 4.93 CEX candidate

This candidate adds PS-button and controller-menu battery support to the existing
native ds45pad plugin for the Xbox-to-PS3 ESP32 bridge. It does not make Sony's stock DS3 driver
recognize the bridge, synthesize F4, or add motion/rumble support.

## Scope

The ds5k report hook accepts only Bluetooth HID devices with VID/PID
054C:0268, the explicitly compiled bridge address C0:CD:D6:8D:8F:4E,
and a 49-byte report ID 1 carrying the bridge generic-wire tag `58 42 01`
in bytes 26–28. In that format, byte 3 bit 4 is Guide (generic button 13).
The hook updates the system PS state at device offset 0x2F4 after the
original report handler succeeds, and flags new data on press/release.
Sticks, ordinary buttons, triggers, report contents, and read scheduling
remain with the original handler. DualSense support stays on its existing
path. Untagged native Sony reports and other controller addresses pass through.

The ESP32 tag occupies opaque vendor bytes. It is emitted only by the generic
pre-F4 builder; the native Sony builder has no tag. This prevents a native
Triangle bit from being interpreted as Guide.

## Battery query support

The ESP32 already supplies the Xbox battery in report byte 30. Generic HID does
not automatically expose that byte to VSH. The bridge hook now caches valid
DS3-format values after successful decoding and answers the one-byte battery
query (`ioctl 4`) for that exact bridge. The existing ioctl-2 controller-menu
capability bit is enabled for it, as on the established DualSense path.

The cache uses existing slot storage and a separate type marker. New HID IDs,
transport changes and object reuse as a DualSense do not reuse bridge battery
metadata. Invalid values or failed report decoding cannot replace the cache.
No initial full-charge answer is invented before a report arrives. A level-zero
report is represented as zero on the DS3 wire; the bridge's local display can
separately label missing Xbox data unknown.

The battery candidate package is under `build/esp32-battery-candidate/`. It
contains only the PS3 payload, its previous installed bridge version for
rollback, instructions and hashes. The already flashed raw-stick ESP32 firmware
is compatible; it does not need another flash. The payload is still 8192 bytes,
with code size `0x1B58`, below the unchanged `0x1C00` context offset. Firmware
OPD verification, host tests and sanitizer tests pass; XMB display is not yet
verified because the console was unreachable at its saved address.

## Build

From the repository root:

```sh
sh tests/run_host_tests.sh
python3 tests/test_reconnect_dump.py
make -C src/kernel PREFIX=powerpc64-linux-gnu- BRIDGE_BDADDR=0xC0CDD68D8F4EULL bridge
make -C src/kernel firmware-check
```

The bridge target creates `src/kernel/ds5k-bridge.bin` separately from the
released payloads. Omitting BRIDGE_BDADDR does not enable bridge support.
For another ESP32, explicitly rebuild with its address; do not broaden the
VID/PID check to every DS3. Use the existing ESP-IDF build workflow for the
matching tagged firmware in the sibling `xbox2ps3/` repository.

The candidate is 8192 bytes, with code below the unchanged context offset
0x1C00. It retains the existing loader/context ABI and kernel signature checks.
No VSH SPRX rebuild or ds5p change is required. The payload linker retains the
same RWX-segment and discarded-build-id warnings as the baseline build.

## Install and test on the confirmed 4.93 CEX console

This is a hardware-unverified candidate. Back up the installed
`/dev_hdd0/plugins/ds45pad/ds5k.bin` and keep recovery access before replacing it.
Copy the candidate `ps3/ds5k.bin` from the bundle to that exact path. Preserve
`ds45pad_vsh.sprx`, `ds5p.bin`, `ds45pad.txt`, `ds5_paired.bin`, and the boot list.
The existing VSH plugin loads the new payload on the next console reboot;
copying it does not replace the payload already resident in memory.

Flash the matching ESP32 files using the bundle's flash_args from its esp32/
directory after sourcing ESP-IDF 5.5.7:

```sh
python -m esptool --chip esp32 -p /dev/ttyUSB0 --before default_reset --after hard_reset write_flash @flash_args
```

Reconnect the controller and PS3. Test a short Xbox-button press, a hold for
the system menu, and release. Verify ordinary buttons and the chosen stick
settings in-game, then check genuine DS3/DualSense behavior separately.
The current ESP32 firmware passes stick axes through raw, apart from the
required 16-bit-to-8-bit conversion. Earlier stick-curve/saturation commands
have been removed. The battery-only PS3 update does not change those settings.
Do not treat successful host tests as console validation.

## Rollback

Restore the backed-up installed ds5k.bin and reboot the PS3. The bundle also
contains the repository's prior ds5k.bin and prior smooth-curve ESP32 app image
under rollback/. Restoring the ESP32 app writes it at 0x10000 using the same
board/partition layout; NVS pairing and settings need no erase. Do not mix in
other firmware targets or an unrelated payload version.

## Battery candidate installation result

Installed on the confirmed 4.93 CEX console at 10.0.0.93. The payload readback
matched SHA-256 `b1a3dd513a5c0410c08fcdd855e852b06f4d3363dd45ba0e692c47e46a3ab915`;
the VSH SPRX and ds5p payload were unchanged. The prior installed bridge payload
was backed up locally under `build/esp32-battery-candidate/ps3-10.0.0.93-before/`
and remotely as `ds5k-before-battery-8d1b52b7.bin` in the same plugin directory.
The user authorized restart and then confirmed the XMB returned and the feature
is working. Network-based post-restart verification timed out; runtime success
is based on that user confirmation. See the candidate's `install-record.json`.
