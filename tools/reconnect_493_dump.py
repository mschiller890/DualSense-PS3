#!/usr/bin/env python3
"""Summarize raw LV2 4.93 memory dumps locally, without printing link keys.

Usage: python3 tools/reconnect_493_dump.py working.bin off.bin failed.bin
Input must begin at LV2 address 0x8000000000000000 (file offset zero).
Reads existing files only; does not connect to, modify, or extract firmware.
Only share the JSON output, not the raw memory dumps.
"""
import argparse
import json
from pathlib import Path
import sys

BASE = 0x8000000000000000


class DumpError(ValueError):
    pass


class Memory:
    def __init__(self, data):
        self.data = data

    def read(self, address, length):
        offset = address - BASE if address >= BASE else address
        if offset < 0 or offset + length > len(self.data):
            raise DumpError("Required address is outside the raw dump")
        return self.data[offset:offset + length]

    def number(self, address, length=8, signed=False):
        return int.from_bytes(self.read(address, length), "big", signed=signed)

    def pointer(self, address):
        value = self.number(address)
        if not BASE <= value < BASE + len(self.data):
            raise DumpError("Invalid or uncaptured kernel pointer")
        return value

    def validate(self):
        if self.data[:4] == b"\x7fELF":
            raise DumpError("Expected raw live LV2 memory, not an ELF file")
        # Unmodified entry words, verified against the supplied 4.93 ELF.
        for address, word in ((0xf0ae4, 0xf821ff61),
                              (0x1104d8, 0xe8e2d838),
                              (0xdddd8, 0xf821ff61)):
            if self.number(address, 4) != word:
                raise DumpError("Unsupported firmware or wrong dump start offset")
        if self.pointer(0x34d3e8) != BASE + 0x40d910:
            raise DumpError("Unexpected 4.93 active Bluetooth table pointer")

    def entries(self, db, offset):
        """Walk the bounded DB list, checking both links to detect bad captures."""
        count = self.number(db + offset + 8)
        if count > 64:
            raise DumpError("Invalid Bluetooth list count")
        sentinel = db + offset + 0x10
        node = self.pointer(sentinel)
        previous = sentinel
        seen = set()
        result = []
        while node != sentinel:
            if node in seen or len(result) >= 64:
                raise DumpError("Cyclic or oversized Bluetooth list")
            if self.number(node + 8) != previous:
                raise DumpError("Inconsistent Bluetooth list links; recapture at rest")
            seen.add(node)
            result.append(self.pointer(node + 0x10))
            previous, node = node, self.pointer(node)
        if len(result) != count or self.number(sentinel + 8) != previous:
            raise DumpError("Bluetooth list changed during capture; recapture at rest")
        return result


def db_address(data):
    # mac_key() / FUN_F0A28 byte layout; byte zero is not part of the MAC.
    return int.from_bytes(bytes(data[i] for i in (6, 7, 4, 1, 2, 3)), "big")


def inspect(memory):
    memory.validate()
    devices = {}

    def device(mac):
        return devices.setdefault(mac, {"active_entry_present": False,
                                        "key_reply_allowed": False,
                                        "db_key_present": False,
                                        "hid_record_present": False})

    # This pointer directly addresses the 32 entries. Do NOT add 0x3e0.
    table = memory.pointer(0x34d3e8)
    active_keys = {}
    for index in range(32):
        entry = table + 32 * index
        flags = memory.number(entry + 8, 4)
        if not flags:
            continue
        mac = memory.number(entry)
        item = device(mac)
        item.update(active_entry_present=True, active_flags=f"0x{flags:08x}",
                    key_reply_allowed=bool(flags & 0x8000))
        if flags & 0x8000:
            active_keys[mac] = memory.read(entry + 0xc, 16)

    ready = bool(memory.number(memory.pointer(0x34c650), 1))
    if ready:
        db = memory.pointer(0x34ca20)
        for entry in memory.entries(db, 0x50):
            mac = db_address(memory.read(entry, 8))
            item = device(mac)
            item["db_key_present"] = True
            if mac in active_keys:
                # Equality only, in-process. No key bytes or key hashes emitted.
                item["db_key_matches_active"] = (
                    memory.read(entry + 8, 16) == active_keys[mac])
        for entry in memory.entries(db, 0x28):
            mac = db_address(memory.read(entry, 8))
            item = device(mac)
            record = memory.number(entry + 8)
            item["hid_record_present"] = bool(record)
            if record:
                item.update(hid_record_valid=bool(memory.number(record, 1)),
                            vid=f"0x{memory.number(record + 2, 2):04x}",
                            pid=f"0x{memory.number(record + 4, 2):04x}")

    connections = memory.pointer(0x34d240)
    for index in range(7):
        entry = connections + index * 0x14e8
        mac = memory.number(entry + 0x10)
        if mac:
            device(mac).setdefault("connections", []).append({
                "slot": index,
                "flags": f"0x{memory.number(entry, 4):08x}",
                "type": memory.number(entry + 0xc, 4),
                "handle": memory.number(entry + 0x28, 2),
            })

    payload = {"available": False}
    # Installed report OPD is ctx + offsetof(ds5k_ctx, opd_report) = ctx+0x28.
    ctx = memory.number(0x356ea8 + 0x68) - 0x28
    try:
        if memory.number(ctx) == 0x4453354b484f4f4b:
            payload = {"available": True}
            for index, name in enumerate(("n_report", "n_conv", "n_send", "n_read")):
                payload[name] = memory.number(ctx + 0x84 + 4 * index, 4)
            payload["last_send_ret"] = memory.number(ctx + 0x94, 4, signed=True)
            payload["rx_ok"] = memory.number(ctx + 0x98, 4)
            slots = []
            for index in range(4):
                slot = ctx + 0xa8 + index * 0x98
                if memory.number(slot):
                    slots.append({"slot": index,
                                  "id": memory.number(slot + 0x3c, 4, signed=True),
                                  "extended": memory.number(slot + 0x2c, 1),
                                  "usb": memory.number(slot + 0x37, 1),
                                  "off": memory.number(slot + 0x39, 1),
                                  "last_report_timebase": memory.number(slot + 0x18)})
            payload["slots"] = slots
    except DumpError:
        payload = {"available": False, "reason": "payload memory not captured"}
    return {"bt_ready": ready, "devices": devices, "payload": payload}


def summarize(paths):
    result = []
    aliases = {}
    for path in paths:
        snapshot = inspect(Memory(Path(path).read_bytes()))
        devices = {}
        for mac, value in sorted(snapshot["devices"].items()):
            if mac not in aliases:
                aliases[mac] = f"device_{len(aliases) + 1}"
            devices[aliases[mac]] = value
        snapshot["devices"] = devices
        snapshot["snapshot"] = Path(path).name
        result.append(snapshot)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dumps", nargs="+", type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(summarize(args.dumps), indent=2))
    except (OSError, DumpError) as error:
        print(f"Cannot inspect dump: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
