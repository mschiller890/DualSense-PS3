# Ready-to-copy plugin files

Copy `plugins/ds45pad/` into `/dev_hdd0/plugins/ds45pad/` after backing up the
console's existing folder and internal `boot_plugins.txt`.

Runtime files:

```text
ds45pad_vsh.sprx      VSH plugin (loads the kernel payloads)
ds45pad.txt           default configuration
ds5k.bin              DualSense/Edge + optional bridge kernel payload
ds5p.bin              DualSense USB pairing / handover payload
ds4k.bin              DualShock 4 kernel payload
ds4p.bin              DualShock 4 USB pairing / handover payload
```

`ds45pad_devices.txt` is a legacy parser reference; `ds45pad_game.sprx` is an
optional legacy in-game build and is not needed for the native layout.

Preserve the console's runtime pairing files if present: `ds5_paired.bin`,
`ds5_keys.bin`, `ds4_paired.bin`, `ds4_keys.bin`. Append the VSH plugin path
after webMAN in the existing internal `boot_plugins.txt`; do not replace
unrelated entries. Reboot after copying finishes.

Keep a FAT32 recovery USB with an empty root `boot_plugins.txt` available.
PS2 game support is installed separately with
`ps2_netemu/install_ps2_netemu.bat` from the source checkout; it is not part of
this plugin folder.

The standard `ds5k.bin` matches the released payload and has the Xbox bridge
compiled out. The address-specific `ds5k-bridge.bin` is built separately into
`src/kernel/` and is not placed in this standard package.

Verify file hashes with `SHA256SUMS` in this directory.
