# Native v2 maintenance tools

Run these from the source checkout. The live recorder reads the console over
HTTP; the other tools read local files. None upload, reboot, modify the console,
extract firmware or decrypt images.

| Tool | Purpose | Input/dependency |
|---|---|---|
| `verify_kernel_firmware.py` | Check all 26 hard-coded OPDs and TOCs | Existing exact decrypted LV2 4.93 ELF; Python standard library |
| `reconnect_493_snapshot.py` | Reproduce selected static disassembly/call evidence | Existing LV2/VSH 4.93 ELFs under `/tmp/opencode`; Capstone |
| `reconnect_493_trace.py` | Continuously log live kernel controller/BT state over webMAN HTTP; optional existing debug UDP listener | Console IP, webMAN memory view, Python standard library |
| `reconnect_493_dump.py` | Summarize live-state snapshots without emitting keys/MACs | Raw local LV2 memory files; Python standard library |

```sh
python3 tools/verify_kernel_firmware.py /tmp/opencode/lv2_493.elf
python3 tools/reconnect_493_dump.py working.bin off.bin failed.bin > reconnect-report.json
```

The dump reader accepts raw kernel memory beginning at file offset zero,
not an ELF. Share its JSON output, not raw dumps. Static ELF verification,
snapshot parsing and a successful controller test are distinct evidence.
The remaining Ghidra scripts refer to older development environments and are
not required to install or build Native v2. See `docs/BUILD.md` and
`docs/DIAGNOSTICO.md` before using historical paths or addresses.

## Continuous live logging

```sh
python3 tools/reconnect_493_trace.py CONSOLE_IP --duration 120 --interval 1 \
  --deep-every 15 --output build/reconnect-trace.jsonl
```

Replace `CONSOLE_IP` with the console's current IPv4 address. It changed on both
restarts during the December 28 investigation. The output path must not already
exist. Keep captures under ignored `build/`; no payload change or restart is
needed. Leave `DIAG=0`.

The fast default was reduced after both Wi-Fi and Ethernet runs hit HTTP
memory-view errors at roughly 450 requests. That observation does not prove a
particular socket-limit cause. `--request-gap 0.05` permits a short faster
burst, but high request rates can interrupt the capture. A requested one-second
interval does not mean a full sample takes one second; acquisition can take
several seconds with the conservative request rate.

Every sample records Bluetooth active-entry flags and connection slots, native
registration and port assignments, pairing-manager state, payload counters,
cached transport state, output return status, and saved-record restoration
progress. Periodic database snapshots add HID-record validity and key-presence/
consistency booleans. Device addresses have stable aliases within one recording;
key bytes and raw memory pages are never written. Counter values and cached
slots are observations, not proof of a currently connected controller.

The recorder uses only `/peek.lv2?ADDRESS`, with firmware checks, bounded
pointers/pages, sequential requests spaced 200 ms apart by default (five per second), an 8 MiB
output limit, and a stop after five consecutive sample failures. Each sample
includes its actual acquisition duration. Polls are non-atomic and can miss a
short-lived connection; this is **kernel-state logging, not an HCI packet trace
or a native LV2 printf log**. An inconsistent database walk is logged as an
error; it is not silently reported as a missing record.

Optional `--marker-file build/markers.txt` appends local phase annotations:

```sh
printf '%s\n' 'PS retry now' >> build/markers.txt
```

`--udp-debug` also listens on local UDP 18194 for **already enabled** Cobra
debug output from the selected console IP. Cobra's raw debug sender uses source IP
`0.0.0.0`; on Linux add `--udp-interface YOUR_ETHERNET_INTERFACE` to accept those
broadcasts only on the chosen interface and source port 18194. The end record
counts all received datagrams separately from accepted debug messages. Earlier
IP-filtered probes did not cover Cobra's zero-source broadcasts.
It does not activate a debug build,
change CFW settings, or patch printf. Common hex/address strings in UDP text
are scrubbed, but this third-party free-form text is not guaranteed suitable
for publication without review. No packets means none were observed during
that capture window, not proof that every kernel logging facility is absent.
Raw existing CFW/boot logs may contain private information; keep them local.

Checks:

```sh
python3 -m unittest discover -s tests -p 'test_reconnect_*.py'
sh tests/run_host_tests.sh
```
