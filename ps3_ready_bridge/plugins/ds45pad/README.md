# DS45Pad plugin files — Xbox bridge build

Copy this folder to `/dev_hdd0/plugins/ds45pad/` after backing up the existing
files. Preserve existing pairing files (`ds5_paired.bin`, `ds5_keys.bin`,
`ds4_paired.bin`, `ds4_keys.bin`).

This package uses the Xbox-to-PS3 ESP32 bridge payload for Bluetooth address
`C0:CD:D6:8D:8F:4E` (built with `BRIDGE_BDADDR=0xC0CDD68D8F4EULL`). The kernel
will claim only that bridge at VID/PID `054C:0268` with bridge generic report
tag `58 42 01`; other pads pass through untouched.

Required files: `ds45pad_vsh.sprx`, `ds45pad.txt`, `ds5k.bin`, `ds5p.bin`,
`ds4k.bin`, `ds4p.bin`. Append
`/dev_hdd0/plugins/ds45pad/ds45pad_vsh.sprx` after webMAN in the internal
`boot_plugins.txt` and reboot.

Keep `DIAG = 0`. Boot log: `/dev_hdd0/tmp/ds45pad_boot.txt`.
Rollback: restore the backed-up standard `ds5k.bin` and reboot.
See the repository `README.md`, `docs/ESP32_PS_BUTTON.md` and
`ps3_ready/README.md` for full details and PS2 emulator setup.
