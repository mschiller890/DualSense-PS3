# Native v2 diagnostics

## Boot log

The plugin appends to `/dev_hdd0/tmp/ds45pad_boot.txt` across starts. Read the
latest `start` block, not just the beginning of the file. The retained SPRX
still prints `1.0.1-ps-usb-candidate`; identify v2 by its binary hashes.

A completed recorded native start includes:

```text
start
...
ds5k_load
ds5k_ret=0x00000001
ds5k_res_lo=...
ds5k_hooked
ds5p_ret=0x00000001
ds5p_res_lo=...
ds5p_known=0x00000001
native_loop
```

The saved count can be zero or another valid count. These return markers are
the observed loader values, not standalone proof of controller functionality.
`ds5p_saved=...` means paired addresses were persisted. The latest v2 capture
reached `native_loop` with one saved controller; the user confirmed reconnect.

## Symptom checklist

| Symptom | First check |
|---|---|
| No new boot-log block | Boot-list entry, correct path, plugin enabled, boot bypass |
| `ds5k_no_file` / `ds5p_no_file` | Required payload path and exactly 8192 bytes |
| Log stops after `ds5k_hooked` | Preserve log; check installed v2 hashes; recover if frozen |
| `native_loop` but input/reconnect fails | Record USB/BT state and exact disconnect method |
| Green/yellow LED, responsive XMB | May be webMAN startup/scan activity |
| Persistent black screen / unresponsive system | Treat as a boot hang; use recovery USB |
| FTP/HTTP timeout | Do not assume remote edits worked; recover locally first |

Read `/dev_hdd0/boot_plugins.txt` before assuming the plugin loaded. A working
boot with only webMAN listed does not validate ds45pad. Keep unrelated entries
when disabling the controller plugin. Do not conflate this software hang with
a diagnosed hardware YLOD condition.

## Optional input log

Keep `DIAG = 0` for the native release. `ds45pad_diag.txt` is an optional
legacy input log and may be absent. Older instructions to enable it, assign
port 7 or invent a PS-button combination do not apply. Native mode has its
own PS handling and does not run the legacy diagnostics loop.

## Continuous reconnect trace

The reconnect regression was reproduced again on 2026-12-28 with both original
v2 and the later ESP32 bridge payload, including with the ESP32 powered off.
USB works; initial wireless connection currently fails before new Bluetooth
input reaches ds5k. The bridge payload was restored after the comparison.
The root cause is not yet established. Historical v2 success does not validate
this new scenario.

Fresh XMB pairing later recovered four tested off/reconnect cycles in the
same boot, including one with the ESP32 bridge active on P2. No payload change
was made. One subsequent authorized reboot also retained working wireless operation.
This remains limited validation, not a permanent-fix guarantee. The bridge
claimed P1 and DualSense P2 after that boot; record actual port assignments
separately from connection success. Retain the working captures.

Use the read-only recorder described in [tools/README.md](../tools/README.md):

```sh
python3 tools/reconnect_493_trace.py CONSOLE_IP --duration 120 --interval 1 \
  --output build/reconnect-trace.jsonl
```

Start recording before pressing PS. Mark the attempt time, try reconnecting,
and keep the trace through the shutdown. If useful, connect by USB afterward
and record the recovery in the same session. Leave `DIAG=0`; this recorder
reads kernel structures instead of consuming pad reports. It requires the
existing webMAN memory view and rejects unsupported firmware signatures.

No full LV1 dump is needed for this HID/BT investigation. A full LV2 dump is
also unnecessary for the state recorder; it fetches bounded pages and saves
only decoded state. Its periodic key checks emit booleans, never key bytes.
This polling trace can miss transient HCI events and cannot supply an exact
Bluetooth disconnect reason by itself.

The existing log extraction found `ds45pad_boot.txt`, `cfw_settings.log` and
`hfw_settings.log` under `/dev_hdd0/tmp/`. No kernel log file was found in the
checked root/tmp listings. The local Cobra 8.5 source's debug implementation
uses UDP 18194 and its ordinary CEX release build does not link that debug
module. An initial 25-second probe accepted no packets from the configured console IP;
that probe did not accept Cobra broadcasts sourced from `0.0.0.0`. Use the
recorder's explicit `--udp-interface` option for that case. This does not justify
installing a different Cobra build or claiming all native logging is absent.

## Local dump comparison if needed

`tools/reconnect_493_dump.py` reads raw live LV2 memory files locally. Inputs
must begin at kernel base `0x8000000000000000` at file offset zero; ELF images
are not accepted. The analyzer checks expected layout words and pointers.

Capture working, controller-off and failed-reconnect states within one boot,
without re-pairing between them, using the console's existing dump facility.
Keep the raw files local, then run:

```sh
python3 tools/reconnect_493_dump.py working.bin off.bin failed.bin > reconnect-report.json
```

Share only the JSON summary. It reports device aliases, key-presence and
consistency booleans, HID-record validity, connection state and available
payload counters. It does not emit key bytes, key hashes or MAC addresses.
Snapshots can miss transient events; malformed/inconsistent lists are rejected,
and uncaptured payload memory is explicitly reported.

For a report, include installed hashes, latest boot-log block, firmware,
controller model, disconnect method, blink duration, brief input/LED behavior,
and whether USB or reboot changes the result. Inspect before changing settings.
