"""Synthetic live-memory captures: no console or real link keys required."""
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

TOOL = Path(__file__).resolve().parents[1] / "tools/reconnect_493_dump.py"
SPEC = importlib.util.spec_from_file_location("reconnect_dump", TOOL)
probe = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(probe)
BASE = probe.BASE
TEST_KEY = b"TEST_KEY_1234567"


def capture():
    data = bytearray(0x800000)

    def put(address, value, size=8):
        offset = address - BASE if address >= BASE else address
        data[offset:offset + size] = value.to_bytes(size, "big")

    for address, value in ((0xf0ae4, 0xf821ff61), (0x1104d8, 0xe8e2d838),
                           (0xdddd8, 0xf821ff61)):
        put(address, value, 4)
    put(0x34d3e8, BASE + 0x40d910)
    put(0x34ca20, BASE + 0x40b788)
    put(0x34c650, BASE + 0x40b688)
    put(0x40b688, 1, 1)
    put(0x34d240, BASE + 0x484808)
    mac = 0x112233445566
    put(0x40d910, mac)
    put(0x40d918, 0xc208, 4)
    data[0x40d91c:0x40d92c] = TEST_KEY
    # Independently encoded DB form of 11:22:33:44:55:66.
    address_bytes = bytes.fromhex("0044556633001122")
    for offset, node, entry in ((0x50, 0x500000, 0x500100),
                                (0x28, 0x500200, 0x500300)):
        sentinel = 0x40b788 + offset + 0x10
        put(0x40b788 + offset + 8, 1)
        put(sentinel, BASE + node)
        put(sentinel + 8, BASE + node)
        put(node, BASE + sentinel)
        put(node + 8, BASE + sentinel)
        put(node + 0x10, BASE + entry)
        data[entry:entry + 8] = address_bytes
    data[0x500108:0x500118] = TEST_KEY
    put(0x500308, BASE + 0x500400)
    data[0x500400:0x500406] = bytes.fromhex("0133054c0ce6")
    # A payload outside the captured address range must be reported unavailable.
    put(0x356ea8 + 0x68, BASE + 0x900028)
    return data, put


class DumpTests(unittest.TestCase):
    def test_device_state_and_sanitized_output(self):
        data, _ = capture()
        result = probe.inspect(probe.Memory(data))
        item = result["devices"][0x112233445566]
        self.assertTrue(item["key_reply_allowed"])
        self.assertTrue(item["db_key_matches_active"])
        self.assertTrue(item["hid_record_valid"])
        self.assertEqual(item["pid"], "0x0ce6")
        self.assertFalse(result["payload"]["available"])
        with tempfile.TemporaryDirectory() as directory:
            paths = [Path(directory) / name for name in ("working.bin", "failed.bin")]
            paths[0].write_bytes(data)
            data[0x40d918:0x40d91c] = (0x4208).to_bytes(4, "big")
            paths[1].write_bytes(data)
            report = probe.summarize(paths)
        self.assertTrue(report[0]["devices"]["device_1"]["key_reply_allowed"])
        self.assertFalse(report[1]["devices"]["device_1"]["key_reply_allowed"])
        text = json.dumps(report)
        self.assertNotIn(TEST_KEY.decode(), text)
        self.assertNotIn(TEST_KEY.hex(), text)
        self.assertNotIn("112233445566", text)

    def test_key_mismatch_is_a_boolean(self):
        data, _ = capture()
        data[0x500108] ^= 1
        item = next(iter(probe.inspect(probe.Memory(data))["devices"].values()))
        self.assertIs(item["db_key_matches_active"], False)

    def test_payload_counters_and_slot(self):
        data, put = capture()
        ctx = 0x600000
        put(0x356ea8 + 0x68, BASE + ctx + 0x28)
        put(ctx, 0x4453354b484f4f4b)
        for offset, value in ((0x84, 31), (0x88, 17), (0x8c, 5), (0x90, 29),
                              (0x94, 0xffffffff), (0x98, 1)):
            put(ctx + offset, value, 4)
        put(ctx + 0xa8, BASE + 0x610000)
        put(ctx + 0xa8 + 0x3c, 9, 4)
        put(ctx + 0xa8 + 0x2c, 1, 1)
        put(ctx + 0xa8 + 0x18, 123456)
        payload = probe.inspect(probe.Memory(data))["payload"]
        self.assertEqual(payload["n_conv"], 17)
        self.assertEqual(payload["last_send_ret"], -1)
        self.assertEqual(payload["slots"][0]["id"], 9)
        self.assertEqual(payload["slots"][0]["last_report_timebase"], 123456)

    def test_missing_db_key_and_missing_hid_are_distinct(self):
        data, put = capture()
        # Empty the key list while leaving the active entry and HID record.
        sentinel = 0x40b788 + 0x60
        put(0x40b788 + 0x58, 0)
        put(sentinel, BASE + sentinel)
        put(sentinel + 8, BASE + sentinel)
        item = next(iter(probe.inspect(probe.Memory(data))["devices"].values()))
        self.assertTrue(item["key_reply_allowed"])
        self.assertFalse(item["db_key_present"])
        self.assertTrue(item["hid_record_valid"])
        self.assertNotIn("db_key_matches_active", item)
        put(0x500308, 0)
        item = next(iter(probe.inspect(probe.Memory(data))["devices"].values()))
        self.assertFalse(item["hid_record_present"])
        self.assertNotIn("hid_record_valid", item)

    def test_reject_bad_list_and_wrong_dump(self):
        data, put = capture()
        put(0x500000, BASE + 0x500000)
        with self.assertRaises(probe.DumpError):
            probe.inspect(probe.Memory(data))
        with self.assertRaises(probe.DumpError):
            probe.inspect(probe.Memory(b"\x7fELF"))
        with self.assertRaises(probe.DumpError):
            probe.inspect(probe.Memory(bytes(0x800000)))


if __name__ == "__main__":
    unittest.main()
