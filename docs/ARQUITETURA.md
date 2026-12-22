# Native v2 architecture

The tested path uses the PS3's native HID gamepad driver. It does not create
an LDD/virtual pad or depend on a plugin injected into each game.

## VSH plugin

`src/main.c` selects `MODE = NATIVE`, loads the kernel payloads through Cobra,
and runs `native_poll()`. `src/native.c` handles the physical PS state and
persists paired controller addresses. The native path does not install the
legacy input hooks or fall back to a virtual pad if loading fails.

The current SPRX is an existing patched binary retained unchanged for v2.
Its loader expects the exact layouts in `src/kernel/ds5k.h`; recompiling a
payload does not automatically update those expectations.

## ds5k payload

Hooks report, ioctl and read slots in the HID gamepad device vtable:

| Slot | Role |
|---|---|
| `+0x68` | Translate extended Bluetooth input; capture motion/battery; send output |
| `+0x50` | Capabilities, battery and controller-menu behavior |
| `+0x38` | Supply sensor/pressure-style pad data |

Output supports compatible rumble, player LEDs and lightbar state. USB and
Bluetooth use their own report framing. Cached slots include the HID ID and
USB/BT state; v2 resets a slot when the same object/ID is reused for a different
transport. Non-target devices pass through the original hooks.

## ds5p payload

`src/kernel/ds5p.c` and `pstart.S` integrate standard-DualSense USB pairing,
Bluetooth name/HID-record restore, deferred attach, same-port USB handover,
charge-only handling and PS wake. Pairing-manager entries can outlive a
transport, so a failed lookup must be checked before accessing `+0xC0`.

Saved-record restore is first scheduled on the timer, then waits for BT DB
readiness with bounded retries. Timer scheduling failure leaves restoration
incomplete; no blocking fallback was added. The kernel DB stores link-key
state; `ds5_paired.bin` stores addresses only, not keys.

The fixed lock OPD is `0x304CC0 -> FUN_135CC`, TOC `0x34FBB0`. The previous
`0x512410` constant was incorrect for the supplied 4.93 image. Descriptor
identity is now checked against that exact ELF.

## Binary layout

| Payload | Code boundary | Template | Context | File size |
|---|---:|---:|---:|---:|
| ds5k | `< 0x1C00` | none | `0x1C00` | `0x2000` |
| ds5p | `< 0x1900` | `0x1900`, `0x26E` bytes | `0x1B80` | `0x2000` |

The payloads are position independent and must not rely on their own TOC or
ordinary data sections; `r2` is the kernel TOC at runtime. Generated ELF OPD
metadata is not copied into the raw `.text` payload. See [build checks](BUILD.md).

## Legacy code boundary

`usb.c`, `passthru.c`, `padldd.c`, `gamehook.c` and legacy stick adjustment
remain in the project for explicit older modes. Their LDD insertion,
combinations, game hooks and calibration are not the tested native workflow.
Do not enable them to address a native reconnect symptom.
