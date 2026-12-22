# Native v2 release — 2026-12-22

## Release identity

Native v2 is the current working local build for the tested standard DualSense
on Evilnat 4.93 CEX. The earlier v1 candidate is withdrawn. Archive names that
still contain `reconnect-candidate-v2` are compatibility names for these same
v2 payload bytes, not a different executable release.

The VSH SPRX was retained unchanged. Its internal banner remains
`1.0.1-ps-usb-candidate`, so that string cannot distinguish v1 from v2.

| File | Size | SHA-256 |
|---|---:|---|
| `ds45pad_vsh.sprx` | 27619 | `781af38150cb92e59dfc14abb4d7bb72d0e4c9e5a47f3303071eb3f0d4ccb2c9` |
| `ds5k.bin` | 8192 | `b0f43ea2ad3c8c4a408314aa62fb625d5c0cc61c3b4cd504747c6e7922f211e6` |
| `ds5p.bin` | 8192 | `39cfd95b8a1ede70bd6a774be15508e9a56ede6eed2aca79ac4443493e2dd323` |

Source and deployment copies match. Runtime binary hashes are unchanged by
the documentation rewrite. `ps3_ready/SHA256SUMS` records the packaged files.

## Fixes in the working build

1. Corrected `DS5K_OPD_LOCK` from `0x512410` to `0x304CC0`, the actual LV2 4.93
   descriptor for `FUN_135CC`. The old constant was outside the initialized
   ELF image. Both saved-record restoration and USB pairing use this call.
2. Guarded absent pairing transports and null bus pointers before access to
   transport `+0xC0` during startup or detach.
3. Reset cached state when a gamepad object and HID ID are recycled between
   USB and Bluetooth. Long report `0x01` is treated as USB only on USB transport.
4. Scheduled the first saved-record restoration on the existing timer rather
   than taking the BT DB mutex from the payload loader's syscall context.
5. Made the payload section check work with mawk and added verification of
   all 26 firmware function descriptors against the supplied 4.93 ELF.

The context/template layout, native port policy and VSH SPRX were preserved.
No speculative link-key preservation or key-clearing bypass was added, and
no upstream PS2-only changes were imported. The combined build succeeded;
the individual contribution of each change was not isolated on hardware.

## Console evidence

The tested console is CECH-2504B, Evilnat 4.93 CEX, Cobra 8.5 Release,
webMAN MOD 1.47.48 and mmCM. Its last confirmed address was `10.0.0.76`.

- Before v2, 15 consecutive recorded starts stopped after `ds5k_hooked`.
- The three newest recorded starts reached `native_loop`.
- The latest recorded start reported one saved controller, and the installed
  SPRX/payload hashes matched v2.
- The user subsequently reported: "Reconnect works, no YLOD!" This confirms
  reconnect and absence of the previously reported boot hang in that test.

No hardware YLOD diagnosis or repair was performed. Broad firmware support,
long-term stability, repeated cold boots, long idle/out-of-range disconnects,
and every USB/standby sequence are not established by that report.

## Host regression check

`sh tests/run_host_tests.sh` passes the existing configuration/legacy-policy
checks and tests executing the real payload C with substituted kernel access.
Regression groups cover reused USB/BT state, transport disappearance, deferred
restoration and bounded retry behavior. The previous source fails those groups.
The kernel regressions also passed Address/Undefined Behavior Sanitizers.
`python3 tests/test_reconnect_dump.py` passes five synthetic-reader tests.

## Static payload check

| Payload | Code size | Required boundary | Total size |
|---|---:|---:|---:|
| ds5k | `0x18B4` | `< 0x1C00` | 8192 |
| ds5p | `0x189C` | `< 0x1900` | 8192 |

The ds5p template is unchanged at `0x1900` (size `0x26E`), context at `0x1B80`.
Initial contexts are zero-filled. All 265/174 direct branch targets and 3/13
stub offsets passed inspection. No payload TOC/data dependency was introduced.
The firmware-dependent check passes all 26 OPDs and rejects the old lock
constant. Host tests alone could not detect that original address error.

## Installation and rollback

Follow the [CFW guide](INSTALAR_CFW.md). Preserve `ds5_paired.bin`, existing
settings and unrelated boot-list entries. Keep the recovery USB available.
The native mode does not need `ds45pad_game.sprx` or virtual-pad configuration.
If a future change hangs, bypass plugin loading and disable ds45pad before
rolling back. Older rollback payloads also contain the bad lock descriptor;
they are historical backups, not an alternative recommended release.
