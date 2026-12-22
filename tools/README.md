# Native v2 maintenance tools

Run these from the source checkout. They operate on local files and do not
upload, reboot, modify the console, extract firmware or decrypt images.

| Tool | Purpose | Input/dependency |
|---|---|---|
| `verify_kernel_firmware.py` | Check all 26 hard-coded OPDs and TOCs | Existing exact decrypted LV2 4.93 ELF; Python standard library |
| `reconnect_493_snapshot.py` | Reproduce selected static disassembly/call evidence | Existing LV2/VSH 4.93 ELFs under `/tmp/opencode`; Capstone |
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
