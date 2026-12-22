# Research notes for Native v2

## Current conclusion

The PS3's kernel HID gamepad path is the basis of the working standard
DualSense implementation. The VSH plugin handles loading/physical PS state;
two compact payloads provide reports, pairing and native cable behavior.
See [architecture](ARQUITETURA.md) and [corrected reconnect findings](RECONNECT_493_FOLLOWUP.md).

## Findings retained

- HID report-to-pad translation is in the LV2 gamepad path, not just a game API.
- USB and Bluetooth require different report framing and output paths.
- Device objects, IDs and pairing entries have lifetimes that require explicit
  cache reset and transport-null checks.
- An ELFv1 function pointer must reference the correct descriptor, including
  its code address and kernel TOC. A plausible numeric constant is not enough.
- The previous lock OPD error escaped mocked host tests. The firmware-dependent
  check now validates all 26 hard-coded descriptors against the exact 4.93 ELF.
- Completed loader logs and user controller tests are different evidence.

## Approaches not used by this release

Legacy LDD registration/insertion, port reassignment, synthesized PS combinations
and optional game hooks are retained in source but are outside Native v2's
workflow. They previously caused duplicate-input/launch problems in this project.
That observation is not a universal claim about every LDD implementation.

Upstream PS2-emulator key export/import and v3.1.6 PS2-only additions were not
needed for this fix and were not imported. The earlier key-loss hypothesis did
not justify changing Bluetooth authentication state; v2 adds no such bypass.

## Provenance

The relevant analysis uses the existing decrypted 4.93 LV2/VSH ELF images,
local disassembly helpers, and the source in this workspace. The Linux
`hid-playstation` driver and the upstream DS45Pad/PS3xPAD projects are credited
protocol/design references in the project README, not evidence that every
upstream feature works in this release.

Older full notes are backed up under `build/docs-before-native-v2/` and contain
superseded claims. Prefer current release notes and checked source constants.
