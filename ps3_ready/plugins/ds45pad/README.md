# DS45Pad plugin files

Copy this folder to `/dev_hdd0/plugins/ds45pad/` after backing up the existing
files. Preserve any existing pairing files (`ds5_paired.bin`, `ds5_keys.bin`,
`ds4_paired.bin`, `ds4_keys.bin`).

Required files: `ds45pad_vsh.sprx`, `ds45pad.txt`, `ds5k.bin`, `ds5p.bin`,
`ds4k.bin`, `ds4p.bin`. Append
`/dev_hdd0/plugins/ds45pad/ds45pad_vsh.sprx` after webMAN in the internal
`boot_plugins.txt` and reboot.

Keep `DIAG = 0`. The boot log is `/dev_hdd0/tmp/ds45pad_boot.txt`.
`ds45pad_game.sprx` is an optional legacy in-game build and is not required.
For Xbox-to-PS3 ESP32 bridge support, use the separately built
`src/kernel/ds5k-bridge.bin` in place of the standard `ds5k.bin`; do not mix
address-specific bridge payloads into the generic package.

See the parent `ps3_ready/README.md`, `README.md` and `docs/ESP32_PS_BUTTON.md`
for details, hashes and recovery.
