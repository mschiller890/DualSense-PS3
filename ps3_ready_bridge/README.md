# Ready-to-copy plugin files — Xbox bridge build

Copy `plugins/ds45pad/` into `/dev_hdd0/plugins/ds45pad/` after backing up the
console's existing folder and internal `boot_plugins.txt`. This package is the
merged DS45Pad plugin with the address-specific bridge `ds5k.bin`
(`BRIDGE_BDADDR=0xC0CDD68D8F4EULL`, code `0x1988 < 0x19F0`, 8192 bytes).

Preserve runtime pairing files (`ds5_paired.bin`, `ds5_keys.bin`,
`ds4_paired.bin`, `ds4_keys.bin`). Append the VSH plugin path after webMAN in
the existing internal `boot_plugins.txt`; do not replace unrelated entries.
Reboot after copying finishes. Keep a FAT32 recovery USB with an empty root
`boot_plugins.txt` available.

The standard non-bridge package remains in `ps3_ready/`.
Verify hashes with `SHA256SUMS`.
