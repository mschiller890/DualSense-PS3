# PS3 DualSense — DS45Pad

Native PS5 DualSense, DualSense Edge and DualShock 4 support for the PS3, with
everything a DualShock 3 does: physical PS button, Sixaxis motion, rumble,
battery reporting, USB pairing, Bluetooth reconnect, USB/Bluetooth handover and
charge-only mode. Up to seven controllers can be used at once in any mix with
DualShock 3 pads.

No virtual pad, port switching or button combinations are required.

## Features

- DualSense (`054C:0CE6`), DualSense Edge (`054C:0DF2`) and DualShock 4
  (`054C:05C4`, `054C:09CC`) on the PS3 kernel HID gamepad driver
- Native input and physical PS button (XMB, games and PS2 emulator)
- Sixaxis motion and pressure-sensitive buttons
- Rumble, player LEDs and per-port lightbar colours (lightbar colour on DS4)
- Battery level and full controller menu (Turn Off the Controller, Controller
  Settings)
- USB pairing through the kernel pairing manager, no Bluetooth search
- USB/Bluetooth handover keeps the controller's port while playing
- Charge-only mode on cable with orange breathing lightbar; PS button wakes
- Bluetooth reconnect after turning the controller off
- PS2 games through the `ps2_netemu` installer, sharing pairings with XMB
- Xbox-to-PS3 ESP32 bridge compatibility (see below)

## Installation

1. Back up `/dev_hdd0/plugins/ds45pad/` and `/dev_hdd0/boot_plugins.txt`.
2. Copy everything from [`ps3_ready/plugins/ds45pad/`](ps3_ready/plugins/ds45pad/)
   to `/dev_hdd0/plugins/ds45pad/`.
3. Keep any existing `ds5_paired.bin`, `ds5_keys.bin`, `ds4_paired.bin` and
   `ds4_keys.bin` on the console; they contain pairing data.
4. Append the plugin path after webMAN and your other required plugins in
   `/dev_hdd0/boot_plugins.txt`:

```text
/dev_hdd0/plugins/ds45pad/ds45pad_vsh.sprx
```

5. Reboot the PS3.

For initial pairing connect a controller with a USB data cable and press PS.
Once paired, unplug the cable and press PS to connect over Bluetooth. To
reconnect after turning the controller off, briefly press PS.

Required files:

```text
ds45pad_vsh.sprx
ds45pad.txt
ds5k.bin
ds5p.bin
ds4k.bin
ds4p.bin
```

`ds45pad_devices.txt` is a legacy parser reference. `ds45pad_game.sprx` is an
optional legacy in-game build and is not needed for the native layout; don't
load it alongside the VSH plugin.

### PS2 games

PS2 games run in the built-in emulator where the VSH plugin is not active.
Run `ps2_netemu/install_ps2_netemu.bat` from a Windows PC on the same network
as the PS3 (Python 3 required), enter the PS3's IP address and wait for
`done: patched emulator installed and verified on the PS3`. The installer
backs up the original emulator on the PS3 and patches it in place. Start a
PS2 game and press PS on the controller; no reboot is needed.

`ps2_netemu/restore_ps2_netemu.bat` removes only this patch. Details are in
[`ps2_netemu/README.txt`](ps2_netemu/README.txt).

### Recovery

Keep a FAT32 USB stick with an empty root `boot_plugins.txt` ready before
enabling the plugin; the repository includes one in [`recovery/`](recovery/).
If the console hangs at boot, insert the USB stick and power on: the console
starts without plugins. Remove the ds45pad entry from the internal
`boot_plugins.txt` and reboot. Unplugging the recovery USB after startup won't
load plugins that were skipped.

### Logs

The boot log is `/dev_hdd0/tmp/ds45pad_boot.txt`. Keep `DIAG = 0`.

## Xbox-to-PS3 ESP32 bridge

The PS3 payload also supports our Xbox-to-PS3 ESP32 Bluetooth bridge, which
appears as a generic `054C:0268` Bluetooth HID gamepad. Support is opt-in per
bridge Bluetooth address at compile time so real DS3 pads and other `054C:0268`
devices are never claimed accidentally.

Build the bridge variant with your ESP32 bridge's BD_ADDR (the confirmed value
for the current bridge is `0xC0CDD68D8F4EULL`):

```sh
make -C src/kernel PREFIX=powerpc64-linux-gnu- \
    BRIDGE_BDADDR=0xC0CDD68D8F4EULL bridge
```

This creates `src/kernel/ds5k-bridge.bin` (8192 bytes) separately from the
standard release payloads and never overwrites `src/kernel/ds5k.bin` or
`ps3_ready/`. A ready-to-copy bridge plugin folder with that payload is in
`ps3_ready_bridge/plugins/ds45pad/`. The bridge build uses `-Os` to keep code
below `DS5K_CTX_OFF` (`0x19F0`). Replace the console's `ds5k.bin` with this file to enable bridge
PS button, battery query, controller-menu capability and 50-byte DS3 rumble
output. The matching ESP32 firmware and build workflow live in the sibling
`xbox2ps3/` repository. See [`docs/ESP32_PS_BUTTON.md`](docs/ESP32_PS_BUTTON.md)
for details and rollback.

## Building

Kernel payloads (`ds5k`, `ds5p`, `ds4k`, `ds4p`) build with a PowerPC64 GCC
toolchain such as `powerpc64-linux-gnu-` or PSL1GHT `ppu-`:

```sh
make -C src/kernel PREFIX=powerpc64-linux-gnu- all
make -C src/kernel PREFIX=powerpc64-linux-gnu- check
```

`make all` includes the `nex` payload linked at `0x2D0000` for the PS2
emulator. Packaging checks run automatically and reject payloads that touch
the TOC/data or omit executable sections such as `.sfpr`.

The VSH plugin (`src/ds45pad_vsh.sprx`) requires the proprietary Sony Cell SDK
PPU toolchain and `scetool`; see [`docs/BUILD.md`](docs/BUILD.md). The working
prebuilt SPRX is kept in `ps3_ready/plugins/ds45pad/`.

## Documentation

- [Documentation index](docs/README.md)
- [Bridge notes](docs/ESP32_PS_BUTTON.md)
- [Build instructions](docs/BUILD.md)
- [Architecture](docs/ARQUITETURA.md)
- [Host checks](tests/README.md)
- [Recovery](recovery/README.md)
- [Pitfalls](docs/PITFALLS.md)

## License

GPL-2.0. See [LICENSE](LICENSE).

Based on the original DS45Pad line of work by domyno6773 and Dobridp; thanks
also to OsirisX for PS3xPAD, aldostools for webMAN MOD, and the Linux
`hid-playstation` contributors for controller protocol documentation.
