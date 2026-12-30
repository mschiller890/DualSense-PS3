# Maintenance handoff — working Native v2

Updated 2026-12-28. **The reconnect issue is open again.** The December 22
success remains a historical result, not a long-term fix guarantee.
Both original v2 and the bridge-enabled ds5k failed the latest wireless test
with the ESP32 off; the bridge build was restored afterward. USB works.
Current console address is `192.168.0.20` over direct Ethernet to the laptop
at `192.168.0.10/24`. Earlier Wi-Fi DHCP addresses changed on each restart. Working checkout is now `/controllerstuff/PS3-Dualsense-main`.

Live logging: `tools/reconnect_493_trace.py`, documented in
[diagnostics](DIAGNOSTICO.md). It requires no payload update, `DIAG` change or
reboot. Root cause remains unproven. Local evidence and the completed authorized
comparison are in `build/console_logs/` and `build/reconnect-ab-v2/RESULT.md`.

## Latest same-boot recovery

After fresh XMB pairing on December 28, the user confirmed three controller-off/
PS reconnects with ESP32 off, then a fourth with ESP32/Xbox active. Live state
confirmed DualSense re-registering as P1 while the bridge remained P2. The
coexistence recorder completed 11 samples without read errors. Payloads and
SPRX were unchanged. This points to prior pairing state as a factor, without
proving its exact mechanism. **One subsequent authorized reboot also retained wireless operation**, confirmed
by the user and live input. In the post-reboot snapshot the bridge was P1 and
DualSense P2; automatic connection order changed the assignments. No forced
port policy was added. This does not establish every cold-boot/standby case.
Do not apply a speculative fix to an already recovered session. Evidence:
`build/console_logs/192.168.0.20/CURRENT_RESULT.md` and adjacent captures.

## Workspace and operating constraints

Working directory: `/controllerstuff/PS3-Dualsense-main`.
The maintained fork is https://github.com/mschiller890/DualSense-PS3.
The owner authorized publication to that fork, superseding the earlier local-only
restriction. Do not create pull requests or push upstream. Use English.
Preserve the working native design: one controller on port 1, physical PS,
motion, rumble, battery, USB pairing/charging/handover. No virtual pad, port 7,
button combination or native-to-legacy fallback. Do not import upstream
v3.1.6 PS2-only changes or rebuild everything from scratch.

Console actions need authorization for their particular scope. Reading logs
is not permission to change files or reboot. The working console's last
confirmed address is `192.168.0.20` (wired); query the user if it changes rather than
assuming a stale mount is live. Earlier `.75` captures are historical.

## Tested platform and current result

- CECH-2504B, 320 GB HDD, Evilnat 4.93 CEX.
- Cobra 8.5 Release, syscall 8 available, webMAN MOD 1.47.48, mmCM.
- Standard DualSense `054C:0CE6`.
- Three newest recorded plugin starts reached `native_loop`; latest start
  had `ds5p_known=1`. Installed files matched v2.
- User confirmation: "Reconnect works, no YLOD!" Record this as successful
  reconnect and absence of the software boot hang in that test, not a
  diagnosed hardware fault or a long-term stability guarantee.

Before v2, both menu-based controller-off and held-PS shutdown reproduced a
roughly two-second blink/shutdown on reconnect, including after a brief PS tap.
Fresh pairing worked, then disconnect reproduced the fault. Reboot helped
when the controller powered the console on. These questions are answered;
USB-only recovery and exhaustive later scenarios were not separately verified.

## Current files and identity

The three runtime hashes and exact sizes are in [release notes](RELEASE_V2.md)
and `ps3_ready/SHA256SUMS`. Source/deployment copies must remain identical.
The VSH SPRX was not rebuilt for v2; its internal version string remains
`1.0.1-ps-usb-candidate`. Candidate-v1 downloads are withdrawn. Candidate-v2
archive names remain compatibility aliases for current v2 bytes.

Key code:

| File | Responsibility |
|---|---|
| `src/native.c` | Payload loading, PS state, paired-address persistence |
| `src/kernel/ds5k.c` | Native reports/ioctl/read, output, cached transport state |
| `src/kernel/ds5p.c` | Pairing, restore, attach, handover and wake |
| `src/kernel/pstart.S` | Pairing and attach thunks/stub offsets |
| `src/kernel/ds5k.h` | Exact shared layouts and verified firmware constants |
| `src/kernel/kcommon.h` | Kernel calls/access helpers, transport byte definition |

## Verified defect and retained hardening

The old mutex-lock descriptor `DS5K_OPD_LOCK=0x512410` was incorrect for the
supplied 4.93 ELF. The actual descriptor is `0x304CC0`, with code
`0x80000000000135CC`, TOC `0x800000000034FBB0`, environment zero.
Both `put_record()` and USB pairing registration call it. Host mocks had not
verified absolute firmware call addresses; `tools/verify_kernel_firmware.py`
now checks all 26 OPDs and rejects the original header.

Other v2 changes guard absent transports/null buses, reset stale USB state
when object/ID pairs are reused for Bluetooth, classify long report 1 using
actual transport, and schedule initial record restore on the timer. The
combined build succeeded; individual effects were not isolated on the console.
Do not add speculative key-state preservation or weaken pairing behavior.

## Fixed payload layout

| Item | Value |
|---|---:|
| Both payload file sizes | `0x2000` / 8192 bytes |
| ds5k code size / context | `0x18B4` / `0x1C00` |
| ds5p code size / template | `0x189C` / `0x1900` |
| ds5p template size / context | `0x26E` / `0x1B80` |
| `DS5P_NFIX` | 60 (`n_fix` offset) |
| `known[]` in ds5p image | context `+0x40` = image `+0x1BC0` |
| Known-controller capacity | 8 |

Payloads cannot depend on their own TOC/data; `r2` is the kernel TOC. The
SPRX loader expects these offsets. Layout changes require separate plugin
build/package/relocation verification. No such change was made for v2.

## Existing analysis assets

Use existing decrypted images; do not assume `/tmp` persists:

- `/tmp/opencode/lv2_493.elf`: SHA-256
  `d7f9d4de3683a18bafb9669b10413cb5580bd38f1045b1021b98bdcf625d6121`.
- `/tmp/opencode/vsh_493.elf`: SHA-256
  `54f6216dd498da243132377b830fa17c74cbe564ec8b8ebd40c0a2b071a525fa`.
- Existing helpers: `ppcdis.py`, `vshdis.py`, `callers.py`, `vshcallers.py`.
  Direct `b/bl` caller scans do not establish absence of indirect callers.
- Durable snapshot: `docs/RECONNECT_493_EVIDENCE.txt`.
- Corrected findings: [RECONNECT_493_FOLLOWUP.md](RECONNECT_493_FOLLOWUP.md).

LV2 kernel base is `0x8000000000000000`, TOC offset `0x34FBB0`; seg0 file
offset `0x10000` maps to the base. VSH seg0 file offset 0 maps to VA `0x10000`;
seg1 file offset `0x6B0000` maps to `0x6C0000`; VSH OPD TOC is `0x6F5558`.
All offsets must be checked against the exact image before reuse.

The retained SPRX has extended LOAD0, shifted LOAD1 at file `0xAD50` /
VA `0xAC60`, TOC base `0x131B0` and relocation offset/size `0xB760`/`0x3D50`.
These are existing binary-patch constraints, not a recipe to rebuild it with
the available generic compiler. Preserve the verified signed binary.

## Verification and release maintenance

Use [BUILD.md](BUILD.md). Required commands from the workspace root:

```sh
sh tests/run_host_tests.sh
python3 tests/test_reconnect_dump.py
make -C src/kernel PREFIX=powerpc64-linux-gnu- all
make -C src/kernel firmware-check LV2_ELF=/tmp/opencode/lv2_493.elf
```

Also verify code/template/context boundaries, zero-filled contexts, branch
and stub targets, and source/package equality before an actual binary change.
`tests/run_bt_native.ps1` is stale; use the shell runner. The existing Makefile
section check now supports mawk. A docs-only update does not rebuild binaries.

Keep private dumps, keys and `ds5_paired.bin` local. Read-only state comparison
is available through `tools/reconnect_493_dump.py`; share only its sanitized
JSON if a future regression requires it. Do not collect memory dumps merely
because ordinary log evidence is sufficient.

## Recovery and next work

A FAT32 USB with an empty root `boot_plugins.txt` recovered this console.
Preserve the internal list and put ds45pad after webMAN. Boot logs append at
`/dev_hdd0/tmp/ds45pad_boot.txt`; `native_loop` is loader progress, not a test
of every controller function. `DIAG` stays zero. The game SPRX is not required.

Do not claim a new fix from the December 28 tests. Continue from current
hashes, the newest boot block and timed reproduction. The previously reporting
DualSense retained a valid HID record and matching stored/active key. Neither
build produced new Bluetooth-converted reports during its failed test; no
missing-key interception is justified by that evidence. Pre-rewrite documents are preserved locally
under `build/docs-before-native-v2/` for historical reference only.


## 2026-12-29 rumble packaging correction

External rumble work produced an installed candidate followed by a reported
boot hang. Its recovery record and DO-NOT-INSTALL notice live in
`build/rumble-candidate/`. Review proved that the `-Os` ELF called register
save/restore helpers in `.sfpr`, while `.text`-only extraction omitted them.
The binary had zero bytes at those branch targets, including the startup
helper. Do not redeploy the original rumble ZIP.

The linker now includes `.sfpr` in `.text`, and a packaging guard rejects
omitted executable sections and mismatched ELF/raw/padded code. The rebuilt
bridge candidate in `build/rumble-packaging-fix/` changes only the missing
helper range, remains 8 KB, and passes host/static checks. Standard ds5k and
ds5p builds also pass in an isolated build directory. The supplied 4.93 ELF
is absent, so no fresh firmware-dependent check is claimed. Release files
and console contents were not changed during this correction; its runtime
status was initially untested; subsequent results are below. See
[the bridge notes](ESP32_PS_BUTTON.md) for hashes.


The user subsequently authorized installing the corrected payload and restoring
its internal boot entry at 192.168.0.20. Both changes completed with FTP read-back
verification on 2026-12-29; webMAN remains first. The installed VSH loader,
ds5p and settings matched their snapshots and were retained. Verified backups
are recorded in `build/rumble-packaging-fix/install-20261229-110711/install-status.json`.
No reboot was issued by the agent. Subsequent boot and rumble results are
recorded below.
A recovery USB with an empty root boot_plugins.txt can override this internal
boot list and needs removal before the user's normal boot test.


### Subsequent Xbox rumble verification — 2026-12-29

The corrected payload was observed loaded with intact helper code. The user
confirmed physical vibration from the direct ESP32 command and PS3 gamepad
tester, and confirmed the motors stop. The wired live trace observed the
bridge actuator capability, PS3 motor requests, L2CAP return 50 and ESP32
forwarding with zero observed Xbox write failures. Evidence:
`build/rumble-packaging-fix/diagnostics/RUNTIME_RESULT.md` and adjacent captures.
No extra firmware patch or PS3 file change/reboot occurred during diagnosis.
The earlier post-fix complaint was not independently reproduced with both
links connected; do not invent its root cause. Opening the ESP32 UART restarted
the bridge and dropped its PS3 link. Keep one serial connection open during
future traces and confirm both links before interpreting absent motor requests.
This verifies the tester case, not every game, standby or reconnect sequence.



## Withdrawn experimental VSH — 2026-12-29

The user authorized trying a newly built VSH with paired-address file recovery.
Host/static checks passed, but the console froze on the waves before XMB;
the new boot log contained only startup markers. This candidate is withdrawn.
Its exact ABI/runtime failure remains unproven. At the user's request the
experimental persistence implementation, tests and PS3DK build helper were
removed from the maintained repository branch. Do not reinstall saved binaries.

The working VSH was restored over FTP and read-back verified as SHA-256
`781af38150cb92e59dfc14abb4d7bb72d0e4c9e5a47f3303071eb3f0d4ccb2c9`.
The user removed ds45pad from boot_plugins.txt; that disabled state was
preserved, leaving webMAN only. The corrected rumble payload and settings
were verified unchanged. No further reboot was issued during rollback.

The original primary paired-address file was unchanged by the failed trial.
A trial-created validated backup was removed when it matched the exact staged
copy; the pre-trial state had no such backup. Original metadata snapshots and
rollback records remain private under
`build/paired-store-hardening-20261229/console-trial-20261229-172202/`.
Preflight found a malformed legacy entry, but that is not proof of the earlier
reconnect root cause. Do not silently rewrite the user's pairing metadata.


## Local native motion candidate — 2026-12-29

After reviewing the exact diff, the user chose original-controller-compatible
motion. The reviewed kernel changes were applied with gyro Y (index 1) for
DS3-compatible yaw. The candidate adds bounded Feature 05 requests over the
verified control queue, named sign/gain/deadzone constants and motion tests.
Existing IMU offsets and ID-less kernel motion-word offsets are retained.
No VSH rebuild or context-layout change is involved. Host/sanitizer and
standard/bridge payload checks pass; see [MOTION.md](MOTION.md).
`build/motion-candidate-20261229/ps3/ds5k.bin` is the uninstalled bridge-enabled
candidate. The console and local release binaries remain on the working build.
No upload, reboot, commit or GitHub push was performed for this motion change.
Physical orientation/gain and factory-calibration accuracy are not verified;
Feature 05 is requested for mode switching, without applying its coefficients.


The user subsequently authorized installing the motion candidate. It was
uploaded at the existing ds5k path and read-back verified on 2026-12-29;
SHA-256 `d534aa63d1d77d5549098faae9fde3be5741058aa54331588dab66570f32f7dd`.
The prior working payload is backed up as
`/dev_hdd0/plugins/ds45pad/ds5k.before-motion-20261229-180341.bin`.
The working VSH, ds5p, settings and enabled boot entry were preserved.
No reboot was issued; runtime validation remains pending the next boot.


## Authorized XMB read-output diagnostic — 2026-12-29

The user approved the reviewed patch and console upload. The diagnostic records
the last original DualSense read return and last four motion words written by
the read hook in unused RX-buffer tail, without changing context layout.
Maintained source and regression assertions are updated. The rebuilt bridge
binary matches the reviewed candidate, SHA-256
`2c6d0d9bbd26b24cddb9857b3365980aaa792ba4c437550ba690575f4bb65880`.
Code size 0x1944 < 0x1C00; binary size 8192. Host/reader tests, sanitizers and
static packaging/TOC checks pass. No fresh full firmware-ELF check is claimed.

The payload was uploaded at the existing ds5k.bin path on 192.168.0.20 with
FTP read-back verification and a verified backup at
`/dev_hdd0/plugins/ds45pad/ds5k.before-xmb-diag-20261229-182342.bin`.
VSH, ds5p, settings and boot list were verified unchanged. No reboot was issued;
new diagnostic runtime validation is pending the next boot. It is not a proven
motion fix. Stable packaged release binaries remain unchanged. Review diff,
private evidence and the install record are in
`build/motion-xmb-diagnostic-20261229/`.
