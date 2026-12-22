# PS3 DualSense — Native v2

Native PS5 DualSense support for the PS3.

The goal is simple: use a regular DualSense as a normal PS3 controller. Port 1, physical PS button, Sixaxis, rumble, battery reporting, USB pairing and Bluetooth reconnect.

No virtual controller, port switching or button combinations.

**Current version: Native v2 (2026-12-22)**

Bluetooth reconnect is now fixed, and the previous black-screen startup issue is gone. The latest three recorded plugin starts successfully reached `native_loop`.

## Features

- Native input on controller port 1
- Physical PS button
- Sixaxis motion
- Rumble
- Battery reporting
- USB pairing and charging
- USB/Bluetooth handover
- Bluetooth reconnect after turning the controller off

## Tested setup

| Component | Version |
|---|---|
| PS3 | CECH-2504B, 320 GB |
| Firmware | Evilnat 4.93 CEX |
| Cobra | 8.5 Release |
| webMAN MOD | 1.47.48 |
| Companion software | mmCM |
| Controller | Standard DualSense (`054C:0CE6`) |

This is the only configuration fully tested with Native v2.

DualSense Edge has some code paths, but USB pairing and full operation haven't been tested. DS4, third-party controllers, PS3HEN, other firmware versions and PS2 emulator support are also untested.

The older 4.84/Rebug notes are from an earlier development setup.

## Installation

1. Back up your existing plugin folder and `/dev_hdd0/boot_plugins.txt`.
2. Copy the contents of [`ps3_ready/plugins/ds45pad/`](ps3_ready/plugins/ds45pad/) to `/dev_hdd0/plugins/ds45pad/`.
3. Keep your existing `ds5_paired.bin` if you've already paired the controller.
4. Add the following line to your existing `boot_plugins.txt`:

```text
/dev_hdd0/plugins/ds45pad/ds45pad_vsh.sprx
```

Place it after webMAN and any other required plugins. Don't replace the entire boot list.

5. Reboot the PS3.

For initial pairing, connect the controller using a USB data cable and press PS. Once paired, unplug it and check wireless input.

To reconnect after turning the controller off, just briefly press PS.

### Required files

```text
ds45pad_vsh.sprx
ds5k.bin
ds5p.bin
ds45pad.txt
```

`ds5_paired.bin` contains pairing data and should be kept between updates.

`ds45pad_devices.txt` is a legacy parser reference. `ds45pad_game.sprx` is also retained for legacy use but isn't needed for Native v2. Don't load it.

## Recovery

Have a FAT32 USB drive with an empty `boot_plugins.txt` ready before enabling the plugin.

The repository includes one in [`recovery/`](recovery/).

If the PS3 gets stuck during startup, use the recovery USB to bypass the internal boot plugin list. Once the console starts, remove the ds45pad entry from the internal `boot_plugins.txt` and reboot.

This was tested on the CECH-2504B.

Unplugging the recovery USB after startup won't load any plugins that were skipped.

## Logs

The boot log is located at:

```text
/dev_hdd0/tmp/ds45pad_boot.txt
```

A normal startup should reach:

```text
ds5k_hooked
ds5p_ret
native_loop
```

Keep `DIAG = 0`. The optional legacy input log isn't needed.

See [`docs/DIAGNOSTICO.md`](docs/DIAGNOSTICO.md) for more details.

webMAN can blink the system LED during startup or scanning. That's normal. A persistent black screen or an unresponsive console isn't.

## Native v2 changes

The main fix was a wrong kernel mutex-lock descriptor.

The old address `0x512410` was incorrect. It has been replaced with `0x304CC0`, the descriptor for `FUN_135CC` in the supplied 4.93 LV2 ELF.

Other changes:

- Firmware checks for all 26 hard-coded function descriptors.
- Transport-null guards.
- USB/Bluetooth cache reset.
- Deferred initial record restoration.

The combined build was tested successfully. I haven't isolated which individual changes contributed to the reconnect fix.

The VSH SPRX and shared payload layout haven't changed.

One leftover: the internal log banner still says `1.0.1-ps-usb-candidate`. This is inherited from the previous build. Use the v2 payload hashes to identify the release.

The old v1 candidate is withdrawn.

## Documentation

- [CFW installation](docs/INSTALAR_CFW.md)
- [Release notes and SHA-256](docs/RELEASE_V2.md)
- [Deployment README](ps3_ready/README.md)
- [Recovery guide](recovery/README.md)
- [Diagnostics](docs/DIAGNOSTICO.md)
- [Architecture](docs/ARQUITETURA.md)
- [Build instructions](docs/BUILD.md)
- [Reconnect maintenance notes](docs/HANDOFF_RECONNECT.md)
- [Console logs](docs/CONSOLE_LOG_REVIEW.md)

## Development

Repository: [mschiller890/DualSense-PS3](https://github.com/mschiller890/DualSense-PS3)

This is my fork, and development happens here. Please don't open pull requests against the original repositories.

The current Linux environment can build the raw PowerPC64 payloads, but doesn't have a VSH plugin SDK. The existing working SPRX is therefore kept as-is. A generic ELF build isn't a replacement.

## Credits

Based on:

- [domyno6773/DualSense-PS3](https://github.com/domyno6773/DualSense-PS3)
- [Dobridp/DS45Pad](https://github.com/Dobridp/DS45Pad)

Also thanks to OsirisX for PS3xPAD, aldostools for webMAN MOD and the Linux `hid-playstation` contributors for their controller protocol work.

## License

GPL-2.0. See [LICENSE](LICENSE).
