# PS3 DualSense — Native v2

Use a PlayStation 5 DualSense controller on a PlayStation 3, with native input support.

The goal of this project is to make the DualSense behave as close as possible to an actual PS3 controller. It runs on controller port 1 and supports the physical PS button, Sixaxis, rumble, battery reporting and both USB and Bluetooth connections.

No virtual controller, port switching or button combinations required.

**Current release: Native v2 — December 22, 2026**

Bluetooth reconnect is fixed, and the black-screen startup issue from earlier builds is resolved. All three most recently recorded plugin starts successfully reached `native_loop`.

## Features

- Native controller input on port 1
- Physical PS button
- Sixaxis motion controls
- Rumble
- Battery reporting
- USB pairing and charging
- USB to Bluetooth handover
- Bluetooth reconnect after turning the controller off

## Tested hardware

Native v2 has been tested on the following setup:

| Component | Configuration |
|---|---|
| Console | PS3 CECH-2504B, 320 GB |
| Firmware | Evilnat 4.93 CEX |
| Cobra | 8.5 Release |
| webMAN MOD | 1.47.48 |
| Companion software | mmCM |
| Controller | Standard DualSense (`054C:0CE6`) |

This is the only configuration I've fully tested with Native v2.

There are some code paths for the DualSense Edge, but USB pairing and general operation haven't been verified. DS4 controllers, third-party controllers, PS3HEN, other firmware versions and PS2 emulator support are also untested.

The older 4.84/Rebug references in the repository are from an earlier development setup.

## Installation

Before installing, make a backup of your existing plugin folder and `/dev_hdd0/boot_plugins.txt`.

1. Copy the contents of [`ps3_ready/plugins/ds45pad/`](ps3_ready/plugins/ds45pad/) to `/dev_hdd0/plugins/ds45pad/`.
2. If you've already paired your controller, keep your existing `ds5_paired.bin`.
3. Add this line to your existing `boot_plugins.txt`:

```text
/dev_hdd0/plugins/ds45pad/ds45pad_vsh.sprx
```

Make sure the entry comes after webMAN and any other required plugins. Don't replace your entire boot plugin list.

4. Reboot your PS3.

### First-time pairing

Connect the DualSense to the PS3 using a USB data cable and press the PS button.

Once paired, disconnect the cable and check that wireless input works.

After that, reconnecting is simple: briefly press the PS button after turning the controller back on.

### Required files

The plugin directory should contain:

```text
ds45pad_vsh.sprx
ds5k.bin
ds5p.bin
ds45pad.txt
```

`ds5_paired.bin` stores the controller pairing data. Keep it when updating the plugin if you don't want to pair again.

A couple of legacy files are still included in the repository:

- `ds45pad_devices.txt` — reference file for the legacy parser.
- `ds45pad_game.sprx` — older game-side plugin. Not required for Native v2 and should not be loaded alongside it.

## Recovery

I'd recommend preparing a recovery USB before enabling the plugin.

Format a USB drive as FAT32 and place an empty `boot_plugins.txt` in its root directory.

There's a ready-made copy in [`recovery/`](recovery/).

If the console gets stuck during startup:

1. Insert the recovery USB.
2. Start the PS3 so it bypasses the internal boot plugin list.
3. Once the console has booted, remove the ds45pad entry from the internal `/dev_hdd0/boot_plugins.txt`.
4. Reboot normally.

This recovery method has been tested on the CECH-2504B.

Removing the USB after startup won't cause the skipped plugins to load. You'll need to reboot after fixing the internal boot list.

## Logs and troubleshooting

The plugin writes its boot log to:

```text
/dev_hdd0/tmp/ds45pad_boot.txt
```

A successful startup should reach these stages:

```text
ds5k_hooked
ds5p_ret
native_loop
```

Keep `DIAG = 0`. The optional legacy input log isn't needed for normal operation.

For more detailed diagnostics, see [`docs/DIAGNOSTICO.md`](docs/DIAGNOSTICO.md).

**A note about the system LED:** webMAN can blink the LED during startup or device scanning. That's normal. A persistent black screen or an unresponsive console is not.

## What changed in Native v2?

The main issue behind the reconnect problems turned out to be an incorrect kernel mutex-lock descriptor.

The previous address, `0x512410`, was wrong. It has been replaced with `0x304CC0`, which points to `FUN_135CC` in the supplied 4.93 LV2 ELF.

The release also includes:

- Firmware checks for all 26 hard-coded function descriptors.
- Additional transport-null guards.
- USB/Bluetooth cache reset.
- Deferred initial record restoration.

The combined build has been tested successfully. I haven't isolated which individual changes were responsible for fixing Bluetooth reconnect, so I'm keeping them together rather than attributing the fix to a single change.

The VSH SPRX and shared payload layout remain unchanged.

**One leftover:** the internal log banner still reports `1.0.1-ps-usb-candidate`. This is inherited from the previous build and doesn't identify the current release. Use the Native v2 payload hashes instead.

The old v1 candidate has been withdrawn.

## Documentation

There's more technical information in the repository if you want to dig into how things work:

| Document | Description |
|---|---|
| [CFW installation](docs/INSTALAR_CFW.md) | Installing on custom firmware |
| [Release notes and SHA-256](docs/RELEASE_V2.md) | Native v2 changes and file hashes |
| [Deployment README](ps3_ready/README.md) | Deployment files and layout |
| [Recovery guide](recovery/README.md) | Boot recovery instructions |
| [Diagnostics](docs/DIAGNOSTICO.md) | Logs and troubleshooting |
| [Architecture](docs/ARQUITETURA.md) | Plugin architecture |
| [Build instructions](docs/BUILD.md) | Building the project |
| [Reconnect maintenance notes](docs/HANDOFF_RECONNECT.md) | Bluetooth reconnect investigation |
| [Console logs](docs/CONSOLE_LOG_REVIEW.md) | Recorded console testing |

## Development

**Repository:** [mschiller890/DualSense-PS3](https://github.com/mschiller890/DualSense-PS3)

This is my fork, and all current development happens here. If you're interested in contributing, please open issues or discussions on this repository rather than submitting pull requests to the original projects.

The current Linux environment can build the raw PowerPC64 payloads, but doesn't have the VSH plugin SDK. Because of that, the existing working SPRX is kept as-is. A generic ELF build isn't a drop-in replacement.

## Credits

This project builds on the work of:

- [domyno6773/DualSense-PS3](https://github.com/domyno6773/DualSense-PS3)
- [Dobridp/DS45Pad](https://github.com/Dobridp/DS45Pad)

Also thanks to OsirisX for PS3xPAD, aldostools for webMAN MOD, and the Linux `hid-playstation` contributors for their work on the DualSense protocol.

## License

GPL-2.0. See [LICENSE](LICENSE).
