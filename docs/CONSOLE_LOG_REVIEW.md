# Console evidence — Native v2

Updated 2026-12-22. The latest confirmed console address is `10.0.0.76`.
The address may change; older `10.0.0.75` files are historical captures.

## Current outcome

The user reported: "Reconnect works, no YLOD!" after installing v2. This is
successful reconnect and absence of the previously reported software boot
hang in that test. There was no hardware YLOD diagnosis or repair, and no
exhaustive long-term stability claim is made.

## Latest boot-log check

The captured log has 51 start blocks. Starts 49, 50 and 51 all reached
`native_loop`; start 50 subsequently logged a saved controller. The latest
block contains:

```text
ds5k_load
ds5k_ret=0x00000001
ds5k_res_lo=0x005C4000
ds5k_hooked
ds5p_ret=0x00000001
ds5p_res_lo=0x005C6000
ds5p_known=0x00000001
native_loop
```

Evidence is preserved locally at
`build/console_logs/10.0.0.76/20261222T193506Z/ds45pad_boot.txt`.
The recorded loader progress alone did not establish reconnect; the user's
subsequent controller test supplied that result.

## Installed-file and startup-list check

The installed SPRX and both payloads matched the v2 hashes in
[RELEASE_V2.md](RELEASE_V2.md). The current captured startup list includes
webMAN followed by ds45pad. The paired-address file is 8 bytes, consistent
with one saved address. It was not included in the release package.
The latest inspection was read-only; it did not reboot or modify console files.

## Earlier failure evidence

At `10.0.0.75`, an older log had 48 starts, with the last 15 stopping at
`ds5k_hooked`, before `ds5p_ret`. The preceding successful start saved the
first paired controller. This localized the stall interval but did not by
itself prove a particular deadlock or hardware failure.

At that earlier inspection, the internal boot list contained only webMAN,
while its backup also listed ds45pad. A successful boot in that configuration
was not proof that the controller plugin had recovered. The old log predated
the v1 candidate upload; it could not validate the candidate's behavior.
A later explicit v1 boot-hang report caused that candidate to be withdrawn.

Earlier CFW settings logs contained syscall-8 disabled/partially-disabled
messages and a failed plugin-disable attempt. The latest captured Cobra-info
entry identified CEX Cobra 8.5 Release, firmware 4.93 and syscall 8 enabled.
These were settings-log records, not an independent continuous runtime trace.

## Indicator versus failure

webMAN uses a yellow blinking LED during startup/scanning. LED color alone
does not identify a fault. A persistent black screen or unresponsive console
is a real hang and needs recovery. The prior LED-only HTTP command affected
the current session; no permanent startup-indicator suppression was installed.

## Captures

Earlier boot/settings logs are in `build/console_logs/10.0.0.75/`.
Raw captures can contain old paths, old binaries and incomplete boot blocks;
read their provenance and newest start marker before drawing conclusions.
Do not replace current release hashes with values from an earlier capture.
