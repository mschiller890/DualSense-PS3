#!/usr/bin/env python3
"""Exercise the omitted-code guard without requiring a cross-compiler."""
import importlib.util
from pathlib import Path
import struct
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location(
    "payload_check", ROOT / "tools/verify_kernel_payload.py")
checker = importlib.util.module_from_spec(spec)
spec.loader.exec_module(checker)


class PackagingTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.elf = self.root / "payload.elf"
        self.header = self.root / "payload.h"
        self.header.write_text("#define DS5K_CTX_OFF 0x20\n#define DS5K_BIN_SIZE 0x40\n")
        self.code = self.root / "payload.code"
        self.image = self.root / "payload.bin"
        self.text = bytes.fromhex("480000044e800020")
        self.code.write_bytes(self.text)
        self.image.write_bytes(self.text.ljust(64, b"\0"))

    def fixture(self, orphan=None):
        names = b"\0.text\0.shstrtab\0.sfpr\0.future_helpers\0"
        data = bytearray(0x100 + 4 * 64)
        data[:6] = b"\x7fELF\x02\x02"
        struct.pack_into(">H", data, 18, 21)
        struct.pack_into(">Q", data, 40, 0x100)
        struct.pack_into(">HHH", data, 58, 64, 4, 2)
        data[0x40:0x40 + len(self.text)] = self.text
        data[0x80:0x80 + len(names)] = names
        struct.pack_into(">IIQQQQIIQQ", data, 0x140,
                         1, 1, 6, 0, 0x40, len(self.text), 0, 0, 4, 0)
        struct.pack_into(">IIQQQQIIQQ", data, 0x180,
                         7, 3, 0, 0, 0x80, len(names), 0, 0, 1, 0)
        if orphan:
            name_offset = names.index(orphan.encode())
            struct.pack_into(">IIQQQQIIQQ", data, 0x1C0,
                             name_offset, 1, 6, 8, 0x48, 4, 0, 0, 4, 0)
        self.elf.write_bytes(data)

    def check(self):
        return checker.verify(self.elf, self.header, "DS5K_CTX_OFF",
                              self.code, self.image)

    def test_complete_payload(self):
        self.fixture()
        self.assertEqual(self.check(), len(self.text))

    def test_omitted_register_helpers(self):
        self.fixture(".sfpr")
        with self.assertRaisesRegex(ValueError, "executable section .sfpr"):
            self.check()

    def test_unknown_executable_section(self):
        self.fixture(".future_helpers")
        with self.assertRaisesRegex(ValueError, "omitted"):
            self.check()

    def test_raw_code_truncated(self):
        self.fixture()
        self.code.write_bytes(self.text[:4])
        with self.assertRaisesRegex(ValueError, "raw code differs"):
            self.check()

    def test_packed_helpers_zeroed(self):
        self.fixture()
        self.image.write_bytes(self.text[:4].ljust(64, b"\0"))
        with self.assertRaisesRegex(ValueError, "omits or changes"):
            self.check()

    def test_context_overlap(self):
        self.fixture()
        self.header.write_text("#define DS5K_CTX_OFF 4\n#define DS5K_BIN_SIZE 64\n")
        with self.assertRaisesRegex(ValueError, "exceeds"):
            self.check()

    def test_truncated_elf(self):
        self.fixture()
        self.elf.write_bytes(self.elf.read_bytes()[:0x110])
        with self.assertRaisesRegex(ValueError, "truncated ELF section table"):
            self.check()


if __name__ == "__main__":
    unittest.main()
