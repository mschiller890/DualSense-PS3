# DS45Pad Native v2 installation files

Copy this folder's files into `/dev_hdd0/plugins/ds45pad/` after backing up
your installed files. Preserve the console's `ds5_paired.bin`.

Required: `ds45pad_vsh.sprx`, `ds5k.bin`, `ds5p.bin`, `ds45pad.txt`.
The devices file is legacy reference; `ds45pad_game.sprx`, if present in the
workspace folder, is not required and should not be loaded for Native v2.

Append the VSH plugin path after webMAN in the existing internal
`boot_plugins.txt`; do not replace unrelated entries. Reboot after copying.
Keep a FAT32 recovery USB with an empty root `boot_plugins.txt` available.

The standard DualSense reconnect and boot were user-confirmed on Evilnat
4.93 CEX / Cobra 8.5. Other firmware, HEN, Edge pairing and DS4 are not
validated by this release. The unchanged plugin still prints its older
candidate banner. The current ds5p SHA-256 is:

```text
39cfd95b8a1ede70bd6a774be15508e9a56ede6eed2aca79ac4443493e2dd323
```

Keep the native defaults and `DIAG = 0`. The boot log is
`/dev_hdd0/tmp/ds45pad_boot.txt`; a completed start reaches `native_loop`.
The parent ready-to-copy README and source checkout documentation contain
full hashes, release evidence, build instructions and recovery details.
