# Stick behavior in Native v2

The tested native path uses the kernel's HID gamepad driver and report
translation. It does not run the legacy `sticks_apply()`/game-hook calibration
pipeline in the VSH native loop.

Keep the supplied settings:

```text
STICK_CALIBRATION = OFF
STICK_SATURATION = 100
STICK_DEADZONE = 0
```

These retained configuration fields belong to legacy adjustment paths; changing
them is not a native reconnect fix. Do not promise that Native v2 applies a
universal DS3 response curve, a Hall-effect correction, or game-specific stick
calibration based only on the older notes.

The legacy `src/sticks.c` and optional game-hook sources remain available for
separate development. Their previous measurements and simulation tables were
not a validation of the current native path on every controller.

If stick behavior is wrong, first record controller model, cable/wireless
transport, the affected game and the actual observed range. Distinguish a
hardware stick issue from report translation before changing the working
release. See [diagnostics](DIAGNOSTICO.md) and [architecture](ARQUITETURA.md).
