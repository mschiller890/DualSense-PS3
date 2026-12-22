# Native v2 status and follow-up

Current baseline: standard DualSense on CECH-2504B / Evilnat 4.93 CEX,
Cobra 8.5 Release, webMAN MOD 1.47.48 and mmCM. The user confirmed reconnect
and boot without the previous hang after installing v2.

| Goal | Current status |
|---|---|
| One native controller, port 1, physical PS button | User confirmed |
| Motion, rumble, battery, USB pairing/charging | User confirmed in this project |
| Same-port native cable workflow | Existing implementation retained |
| Reconnect after controller shutdown | User confirmed with v2 |
| Resolve reported boot hang | Latest starts complete; user reports no hang |
| Verify hard-coded firmware call descriptors | All 26 checked against supplied 4.93 ELF |
| Refresh README, deployment and maintenance docs | Completed for Native v2 |

## Follow-up validation

Keep the working build as baseline. Repeated cold boots, controller-started
and power-button boots, long idle/out-of-range disconnects, standby sequences,
USB handover/charge-only wake combinations and longer play sessions can expand
confidence. They are coverage gaps, not claims of remaining failures.

Do not extend this validation into unsupported firmware, Edge USB pairing,
DS4 or PS3HEN without separate address/protocol review and console results.
No PS2-emulator compatibility claim is made.

## Maintenance priorities

1. Preserve exact v2 binary identity and recovery material.
2. Investigate only a reproducible regression with current logs and hashes.
3. Keep the firmware descriptor check alongside host/layout checks.
4. Avoid speculative key-state changes, upstream offset imports, and virtual-pad
   fallbacks in the native path.

No feature rewrite or upstream merge is required merely because v2 works.
See [release notes](RELEASE_V2.md) and [maintenance handoff](HANDOFF_RECONNECT.md).
