# Native v2 — ready-to-copy files

Release date: 2026-12-22. The user confirmed Bluetooth reconnect and boot
without the previous black-screen hang on Evilnat 4.93 CEX, Cobra 8.5,
webMAN MOD 1.47.48 and a standard DualSense. Broader firmware/controller and
long-term stability coverage is not established.

## Install

1. Back up the console's current plugin folder and internal `boot_plugins.txt`.
2. Copy `plugins/ds45pad/` into `/dev_hdd0/plugins/ds45pad/`.
3. Preserve the console's `ds5_paired.bin`; it is runtime controller data.
4. Append `/dev_hdd0/plugins/ds45pad/ds45pad_vsh.sprx` after the existing
   webMAN entry in `/dev_hdd0/boot_plugins.txt`. Do not replace the entire list.
5. Reboot only after copying has finished. Pair initially with a USB data cable
   and PS; after controller shutdown, briefly tap PS to reconnect.

In the full archive, `boot_plugins.txt.example` is an append example;
`recovery/boot_plugins.txt` is the separate, intentionally empty USB bypass.

The required runtime files are `ds45pad_vsh.sprx`, `ds5k.bin`, `ds5p.bin` and
`ds45pad.txt`. The devices file is a legacy parser reference, not a native
support extension. The extra `ds45pad_game.sprx` retained in the workspace
folder is legacy and is not required or loaded for this release.

Keep `MODE = NATIVE`, `DIAG = 0`, `INSERT_INTO_GAME = 0`,
`ALLOW_INSERT_COMBO = 0`, `BT_PS_COMBO = NONE`, and `MAX_PADS = 1`.
No virtual pad, port reassignment or PS-button combination is needed.

## Archives and file identity

`ds45pad-native-v2.zip` is the full native install package: required plugin,
payloads, default configuration, devices reference, and this README.
`ds45pad-reconnect-candidate-v2.zip` and the unversioned candidate archive
are compatibility upgrade packages containing the same two v2 payloads and
updated notes; they do not contain a different runtime release. v1 is withdrawn.

Use `SHA256SUMS` for the packaged runtime/config files. The unchanged SPRX
still logs `1.0.1-ps-usb-candidate`; use hashes to distinguish payload versions.
Native v2 corrects the kernel mutex-lock OPD to `0x304CC0`, and retains the
transport/null guards and deferred record-restore hardening.

## Logs and recovery

Boot log: `/dev_hdd0/tmp/ds45pad_boot.txt`. Inspect the latest `start` block;
a completed native start reaches `ds5k_hooked`, `ds5p_ret`, `native_loop`.
The optional input diagnostic log is disabled. Normal webMAN LED activity
alone is not a hang; an unresponsive black screen is.

Keep a FAT32 USB with an empty root `boot_plugins.txt` ready. This bypass was
confirmed on the tested console. If a later build hangs, bypass loading and
remove only ds45pad from the internal list, keeping webMAN/FTP available.
Old files in `reconnect_rollback/` are historical backups that also contain
the bad lock descriptor; they are not recommended as a working alternative.

The full source checkout has the main README and the detailed documents in
`docs/`, including release evidence, architecture, build checks and diagnostics.
No live console file or executable was changed by this documentation update.
