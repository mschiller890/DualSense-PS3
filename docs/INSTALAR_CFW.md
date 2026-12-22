# Install Native v2 on the tested CFW setup

This guide applies to the tested Evilnat 4.93 CEX / Cobra setup. See
[release notes](RELEASE_V2.md) for hashes and validation limits. Other kernels
and PS3HEN are not validated by these results.

## Prepare

Back up `/dev_hdd0/boot_plugins.txt` and the installed ds45pad folder. Keep
`ds5_paired.bin` if it already exists. Prepare a FAT32 USB with an empty root
`boot_plugins.txt`; the empty file is supplied in `recovery/` in this checkout.
This bypass recovered the tested console from the earlier software hang.

## Copy files

Copy from `ps3_ready/plugins/ds45pad/` to `/dev_hdd0/plugins/ds45pad/`:

| File | Role |
|---|---|
| `ds45pad_vsh.sprx` | Required VSH loader and physical PS handling |
| `ds5k.bin` | Required native reports, rumble, motion and battery payload |
| `ds5p.bin` | Required USB pairing, saved-record restore and handover payload |
| `ds45pad.txt` | Configuration; use the native defaults |
| `ds45pad_devices.txt` | Legacy parser reference; does not add native device support |

The extra `ds45pad_game.sprx` in the workspace folder is legacy and is not
needed for Native v2. Do not load it into games for this setup. No SDK or
compilation is needed to install the supplied v2 binaries.

## Enable startup

Preserve the existing boot list and append ds45pad last. On the tested console:

```text
/dev_hdd0/plugins/webftp_server.sprx
/dev_hdd0/plugins/ds45pad/ds45pad_vsh.sprx
```

Use your existing webMAN path if it differs; do not rename a working webMAN
binary or replace unrelated entries. The one-line `ps3_ready/boot_plugins.txt`
is an append example, not a complete replacement for your boot list.

Keep `MODE = NATIVE`, `DIAG = 0`, `MAX_PADS = 1`, `BT_PS_COMBO = NONE`,
`INSERT_INTO_GAME = 0` and `ALLOW_INSERT_COMBO = 0`. Keep Cobra and the required
syscall 8 service available while using this loader. No port reassignment,
controller combination or game-process plugin is required.

## Reboot and pair

Finish copying both payloads before rebooting; they remain resident until the
next boot. For a first pairing, connect a USB data cable and press PS. Test
wireless input after unplugging. After controller shutdown, briefly tap PS to
reconnect. Existing `ds5_paired.bin` stores paired addresses and must not be
replaced with an empty release file.

Inspect the newest `start` block in `/dev_hdd0/tmp/ds45pad_boot.txt`. It should
reach `ds5k_hooked`, `ds5p_ret` and `native_loop`. The loader's return markers
alone do not prove every controller function; also test physical input.

## Recover if a later build hangs

Use the prepared recovery USB. After reaching a working system, remove only
the ds45pad line from the internal boot list and retain webMAN/FTP. Back up
logs before replacing files. If services do not respond, remote edits have
not succeeded; recover locally first. Do not rebuild the database or format
the drive merely to remove one plugin entry.

A successful boot with ds45pad absent does not validate the plugin. Unplugging
the recovery USB after boot does not load skipped plugins. Only re-enable a
known build deliberately, with the recovery USB available.
