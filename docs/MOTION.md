# Sixaxis motion

Sixaxis motion is handled by the normal kernel payloads (`ds5k` for DualSense
and DualSense Edge, `ds4k` for DualShock 4, and `nex` for PS2 games). The
payload captures signed 16-bit little-endian gyroscope and accelerometer
samples from the extended reports, converts them into DS3-compatible axis
values centered at 512 and bounded to `0..1023`, and fills the motion fields
on the kernel read path (`ds5k_read` and `ds5k_read40`).

- DualSense USB report `0x01`: gyro at offsets 16–21, accel at 22–27.
- DualSense Bluetooth report `0x31`: gyro at 17–22, accel at 23–28.
- DualShock 4: gyro at 12–17, accel at 18–23 in its report layout.

Tunables live in `struct ds5k_ctx` (`acc_div`, `gyro_div`, `sign`) and default
to 72, 12 and `0xB`. The read hook preserves buttons, sticks and triggers and
only writes the motion words at kernel-buffer offsets 40/42/44/46 when motion
is enabled and the extended report has been seen.

Older local motion-candidate notes under `build/` are historical and are
superseded by this implementation. Host tests and console validation are
separate; verify flat/rest gravity, tilt directions, yaw and USB/BT handover
on hardware as needed.
