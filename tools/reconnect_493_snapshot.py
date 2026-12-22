#!/usr/bin/env python3
"""Read-only evidence snapshot from the existing decrypted 4.93 ELFs.

Usage: python3 tools/reconnect_493_snapshot.py [ELF_DIRECTORY]
Requires capstone. Does not extract firmware, decrypt files, or patch binaries.
LV2 addresses in the output omit the 0x8000000000000000 base.
"""
import hashlib
from pathlib import Path
import struct
import sys

from capstone import Cs, CS_ARCH_PPC, CS_MODE_64, CS_MODE_BIG_ENDIAN


class Image:
    def __init__(self, path, digest, base=0):
        self.data = path.read_bytes()
        actual = hashlib.sha256(self.data).hexdigest()
        if actual != digest:
            raise ValueError(f"Unexpected firmware image: {path} (SHA-256 {actual})")
        if self.data[:6] != b"\x7fELF\x02\x02":
            raise ValueError(f"Expected a big-endian ELF64: {path}")
        self.name = path.name
        self.digest = actual
        phoff = struct.unpack_from(">Q", self.data, 32)[0]
        entsize, count = struct.unpack_from(">HH", self.data, 54)
        self.segments = []
        for i in range(count):
            kind, flags, offset, va, _, size, _, _ = struct.unpack_from(
                ">IIQQQQQQ", self.data, phoff + entsize * i)
            if kind == 1:
                self.segments.append((va - base, offset, size, flags))

    def read(self, address, size):
        for va, offset, length, _ in self.segments:
            if va <= address and address + size <= va + length:
                start = offset + address - va
                return self.data[start:start + size]
        raise ValueError(f"Unmapped range in {self.name}: {address:x}+{size:x}")

    def word(self, address):
        return int.from_bytes(self.read(address, 4), "big")

    def callers(self, target):
        # Direct b/bl only. Does not prove absence of indirect callers.
        result = []
        for va, offset, size, flags in self.segments:
            if not flags & 1:
                continue
            for delta in range(0, size - 3, 4):
                word = struct.unpack_from(">I", self.data, offset + delta)[0]
                if word >> 26 != 18:
                    continue
                displacement = word & 0x03fffffc
                if displacement & 0x02000000:
                    displacement -= 0x04000000
                address = va + delta
                destination = displacement if word & 2 else address + displacement
                if destination == target:
                    result.append(f"{address:08x} {'bl' if word & 1 else 'b'}")
        return result

    def dis(self, start, length):
        print(f"\n{self.name}: {start:08x}+{length:x}")
        decoder = Cs(CS_ARCH_PPC, CS_MODE_64 | CS_MODE_BIG_ENDIAN)
        decoder.skipdata = True  # Padding must not hide subsequent instructions.
        for item in decoder.disasm(self.read(start, length), start):
            print(f"{item.address:08x}: {item.bytes.hex():<10} "
                  f"{item.mnemonic:<10} {item.op_str}")


def main():
    directory = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("/tmp/opencode")
    vsh = Image(directory / "vsh_493.elf",
                "54f6216dd498da243132377b830fa17c74cbe564ec8b8ebd40c0a2b071a525fa")
    lv2 = Image(directory / "lv2_493.elf",
                "d7f9d4de3683a18bafb9669b10413cb5580bd38f1045b1021b98bdcf625d6121",
                0x8000000000000000)
    print("PS3 4.93 reconnect static evidence; no runtime observation")
    for image in (vsh, lv2):
        print(f"{image.name}: SHA-256 {image.digest}")

    print("\nLV2 pointers (TOC slot -> object):")
    for slot in (0x34ca18, 0x34ca20, 0x34d3e8, 0x34d240, 0x34bc08):
        target = int.from_bytes(lv2.read(slot, 8), "big")
        print(f"{slot:08x} -> {target:016x}")
    ioctl_table = int.from_bytes(lv2.read(0x34bc08, 8), "big")
    ioctl_table &= 0x7fffffffffffffff
    displacement = int.from_bytes(lv2.read(ioctl_table + 4 * 6, 4), "big", signed=True)
    print(f"Gamepad ioctl 6 -> {ioctl_table + displacement:08x}")

    print("\nxsetting export entries (NID, OPD, code):")
    for index in range(21):
        nid = vsh.word(0x63be2c + 4 * index)
        opd = vsh.word(0x63bea0 + 4 * index)
        code = vsh.word(opd)
        if code in (0x44c10c, 0x46cc54):
            print(f"{nid:08x} {opd:08x} {code:08x}")

    print("\nBluetooth function table at 0x6ca188 (offset, OPD, code):")
    for slot in (0x20, 0x24, 0x28, 0x38, 0x3c, 0x40, 0x44, 0x54, 0x58):
        opd = vsh.word(0x6ca188 + slot)
        print(f"+{slot:02x} {opd:08x} {vsh.word(opd):08x}")

    print("\nLV2 operation-0x0c object vtable (offset, OPD, code):")
    normalize = lambda address: address & 0x7fffffffffffffff
    table = normalize(int.from_bytes(lv2.read(0x34c898, 8), "big"))
    print(f"TOC 0034c898 -> {table:08x}")
    for slot in range(0, 0x28, 8):
        opd = normalize(int.from_bytes(lv2.read(table + slot, 8), "big"))
        code = normalize(int.from_bytes(lv2.read(opd, 8), "big"))
        print(f"+{slot:02x} {opd:08x} {code:08x}")

    for image, targets in ((vsh, (0x44c10c, 0x46cc54, 0x46f3f4,
                                  0x48de04, 0x48deec, 0x4900fc,
                                  0x48dd14, 0x46fccc)),
                           (lv2, (0xf0ae4, 0xf8a14, 0x1119f8))):
        for target in targets:
            print(f"\n{image.name}: direct b/bl callers of {target:08x}:")
            print("\n".join(image.callers(target)) or "(none found)")

    for image, ranges in (
        (vsh, ((0x44c10c, 0x5c), (0x44db14, 0x4c), (0x45136c, 0x4c),
               (0x46cc54, 0xc), (0x46af04, 0x98), (0x46addc, 0x6c),
               (0x46f294, 0x298), (0x48de04, 0x88), (0x48deec, 0xa0),
               (0x4900fc, 0xbc), (0x4902f8, 0x48),
               (0x46ff2c, 0x18), (0x470088, 0x18),
               (0x46ec14, 0x70))),
        (lv2, ((0xf0a28, 0x1f0), (0xef478, 0x90), (0xf0c98, 0x60),
               (0xde25c, 0x40), (0xfcb88, 0xc4), (0xf16e0, 0x4c),
               (0xf52a4, 0xf8), (0xf79d4, 0x58), (0xf7fb4, 0xa8),
               (0x1119f8, 0x208), (0x10bbac, 0x28), (0x10bda8, 0x18),
               (0x10bae8, 0x60), (0xf9a18, 0x48))),
    ):
        for start, length in ranges:
            image.dis(start, length)


if __name__ == "__main__":
    main()
