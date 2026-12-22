# Native v2 release notes (former candidate filename)

Native v2, dated 2026-12-22, is now the working local release on the tested
Evilnat 4.93 CEX / Cobra 8.5 / webMAN MOD 1.47.48 setup with a standard
DualSense. The user confirmed reconnect and boot without the previous hang.
The three newest recorded plugin starts reached `native_loop`. Broader and
long-term coverage remains unverified. v1 is withdrawn.

## Runtime files and SHA-256

| File | Bytes | SHA-256 |
|---|---:|---|
| ds45pad_vsh.sprx | 27619 | 781af38150cb92e59dfc14abb4d7bb72d0e4c9e5a47f3303071eb3f0d4ccb2c9 |
| ds5k.bin | 8192 | b0f43ea2ad3c8c4a408314aa62fb625d5c0cc61c3b4cd504747c6e7922f211e6 |
| ds5p.bin | 8192 | 39cfd95b8a1ede70bd6a774be15508e9a56ede6eed2aca79ac4443493e2dd323 |

The SPRX is unchanged and retains its internal candidate banner. Its layout
matches these payloads. Archive names containing `reconnect-candidate-v2`
are compatibility names for these exact v2 bytes.

## Changes

The wrong mutex-lock descriptor `0x512410` was corrected to `0x304CC0`, the
verified descriptor for `FUN_135CC` in the supplied 4.93 LV2 ELF. Both saved
record restoration and USB pairing registration use it. All 26 function
addresses/TOCs are now checked against that exact firmware image.

The build also guards missing pairing transports and null bus pointers,
resets stale USB/BT cached state when object/ID pairs are reused, classifies
long report 1 by actual transport, and defers the first record restore onto
the existing timer. No key-preservation bypass or PS2-only upstream changes
were added. The individual changes were not isolated in hardware A/B tests.

## Host check

The existing policy tests, actual-payload host regressions and five synthetic
dump-reader tests pass. Kernel regressions also passed sanitizers. The new
firmware check rejects the old lock descriptor; host mocks alone had missed it.

## Static payload check

Code sizes are `0x18B4` for ds5k and `0x189C` for ds5p, within their respective
`0x1C00` and `0x1900` boundaries. Both files are 8192 bytes; ds5p template
`0x1900` and context `0x1B80` are unchanged. Branch/stub targets and initial
contexts passed checks. Source and deployment copies match.

## Updating an existing installation

The candidate-named upgrade archives contain only the two payloads under
`plugins/ds45pad/` plus this note. Back up existing files, replace both `.bin`
files in `/dev_hdd0/plugins/ds45pad/`, preserve the working SPRX/settings and
`ds5_paired.bin`, then reboot after copying finishes. For a new installation,
use the full native-v2 archive or the ready-to-copy directory and its README.

Keep the recovery USB with an empty root `boot_plugins.txt` available.
If a future build hangs, bypass loading and disable ds45pad before restoring
files. Older rollback payloads contain the same pre-v2 bad lock descriptor;
they are historical backups, not a recommended release. No hardware YLOD
repair is claimed by this software result.
