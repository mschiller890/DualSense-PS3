# PS3 DualSense — Native v2

Use a standard PS5 DualSense as one native PS3 controller: port 1, the physical
PS button, motion, rumble, battery reporting, USB pairing and charging, and
Bluetooth reconnect. No virtual pad, port-7 reassignment, or button combination
is needed.

**Current release: Native v2, 2026-12-22.** The user confirmed that reconnect
works and the previous black-screen boot hang no longer occurs. The three
newest recorded plugin starts reached `native_loop`. This is confirmation on
the setup below, not a guarantee for other firmware or every disconnect case.

## Tested setup and support

| Item | Confirmed setup |
|---|---|
| Console | CECH-2504B, 320 GB HDD |
| Firmware | Evilnat 4.93 CEX |
| Kernel services | Cobra 8.5 Release; syscall 8 enabled |
| Companion software | webMAN MOD 1.47.48, mmCM |
| Controller | Standard DualSense, USB VID/PID `054C:0CE6` |

Earlier 4.84/Rebug notes describe a different test setup. They are not the
support target for this release. DualSense Edge has partial code paths but
its USB pairing and full operation are not validated here. DS4, clones,
other kernels, PS3HEN, and PS2-emulator operation are not validated by this
release. Signature checks are safeguards, not proof of compatibility.

## What works

The user reported the native controller functions working before the final
reconnect fix; v2 preserves that implementation and resolves the reported
reconnect/startup failure on the same console.

| Behavior | Status on the tested setup |
|---|---|
| One controller on port 1; physical PS button | User confirmed |
| Sixaxis motion, rumble, battery reporting | User confirmed |
| USB pairing, charging and cable handover | User confirmed in this project |
| Bluetooth reconnect after controller shutdown | User confirmed with v2 |
| Boot after enabling the plugin | Logs reach `native_loop`; user reports no hang |

Repeated cold boots, long idle/out-of-range cycles, every USB/standby sequence,
and wider controller/firmware coverage remain follow-up validation, not known
failures. The reported green/yellow freeze was a software boot hang; these
results do not establish or repair a hardware YLOD condition.

## Install or update

1. Back up the installed plugin folder and `/dev_hdd0/boot_plugins.txt`.
2. Copy the files in [ps3_ready/plugins/ds45pad](ps3_ready/plugins/ds45pad/)
   into `/dev_hdd0/plugins/ds45pad/`. Keep your existing `ds5_paired.bin`:
   it is controller data, not a release file.
3. Append the following line to the existing boot list, after webMAN and
   other required plugins. Do not overwrite the whole list with the sample.

   ```text
   /dev_hdd0/plugins/ds45pad/ds45pad_vsh.sprx
   ```

4. Reboot after all files have finished copying. Payloads load once per boot.
5. For initial pairing, connect a USB data cable and press PS, then unplug
   and test wireless input. To reconnect after turning the controller off,
   briefly tap PS.

The native installation needs `ds45pad_vsh.sprx`, `ds5k.bin`, `ds5p.bin`, and
`ds45pad.txt`. `ds45pad_devices.txt` remains a legacy parser reference; it does
not extend native kernel support. `ds45pad_game.sprx`, retained in the source
package for legacy use, is not required and should not be loaded for Native v2.

See [CFW installation](docs/INSTALAR_CFW.md),
[release notes and SHA-256 values](docs/RELEASE_V2.md), and
[the deployment README](ps3_ready/README.md).
The [full Native v2 archive](ps3_ready/ds45pad-native-v2.zip) contains the
native install files and updated release/recovery notes.

## Recovery and logs

Keep a FAT32 recovery USB with an **empty** root `boot_plugins.txt` ready;
[recovery/boot_plugins.txt](recovery/boot_plugins.txt) is the supplied empty
file. See the [recovery guide](recovery/README.md). This bypass was confirmed
on the tested console. If boot hangs, use it
and remove only the ds45pad entry from the internal boot list before testing
again. Unplugging the USB after startup does not load skipped plugins.

The append-only boot log is `/dev_hdd0/tmp/ds45pad_boot.txt`. Normal native
startup reaches `ds5k_hooked`, `ds5p_ret`, and `native_loop`. Keep `DIAG = 0`;
the optional legacy input log is not needed. See [diagnostics](docs/DIAGNOSTICO.md).

webMAN can blink the system LED during startup or scanning. Blinking alone
is not a failure; a persistent black screen or unresponsive console is.

## Changes in v2

The decisive verified defect was a wrong kernel mutex-lock descriptor:
`0x512410` was corrected to `0x304CC0`, the descriptor for `FUN_135CC` in the
supplied 4.93 LV2 ELF. All 26 hard-coded function descriptors now pass a
firmware check. v2 also retains transport-null guards, USB/BT cache reset,
and deferred initial record restoration. The combined build was tested;
individual contributions to reconnect success were not isolated.

The VSH SPRX and shared payload layout are unchanged. Its internal log banner
still reads `1.0.1-ps-usb-candidate`; identify this release by the v2 payload
hashes, not that inherited banner. The earlier v1 candidate is withdrawn.

## Development and documentation

- [Documentation index](docs/README.md)
- [Architecture](docs/ARQUITETURA.md)
- [Build and required checks](docs/BUILD.md)
- [Current maintenance handoff](docs/HANDOFF_RECONNECT.md)
- [Console evidence](docs/CONSOLE_LOG_REVIEW.md)

This version is maintained in [mschiller890/DualSense-PS3](https://github.com/mschiller890/DualSense-PS3).
Changes are published directly to this fork. Do not open upstream pull requests
or push to the original repositories.
The current Linux environment builds the raw payloads with the available
PowerPC64 compiler; it does not have a VSH plugin SDK. Do not replace the
working SPRX with a generic ELF build.

## Credits and license

Based on [domyno6773/DualSense-PS3](https://github.com/domyno6773/DualSense-PS3)
and [Dobridp/DS45Pad](https://github.com/Dobridp/DS45Pad). Thanks to OsirisX for
PS3xPAD, aldostools for webMAN MOD, and the Linux `hid-playstation` contributors
for controller protocol references. These projects are credited sources, not
compatibility guarantees. Licensed under GPL-2.0; see [LICENSE](LICENSE).
