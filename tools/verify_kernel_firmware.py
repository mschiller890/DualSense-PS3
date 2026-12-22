#!/usr/bin/env python3
"""Verify payload OPD constants against the existing decrypted LV2 4.93 ELF.

Does not extract, decrypt or modify firmware. Requires the supplied 4.93 ELF.
Usage: python3 tools/verify_kernel_firmware.py /tmp/opencode/lv2_493.elf
"""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import sys

BASE = 0x8000000000000000
FIRMWARE_SHA256 = "d7f9d4de3683a18bafb9669b10413cb5580bd38f1045b1021b98bdcf625d6121"


def verify(elf_path, header_path):
    image = elf_path.read_bytes()
    if hashlib.sha256(image).hexdigest() != FIRMWARE_SHA256:
        raise ValueError("LV2 ELF is not the previously verified 4.93 image")
    phoff = struct.unpack_from(">Q", image, 32)[0]
    size, count = struct.unpack_from(">HH", image, 54)
    segments = []
    for i in range(count):
        kind, _, offset, va, _, length, _, _ = struct.unpack_from(
            ">IIQQQQQQ", image, phoff + i * size)
        if kind == 1:
            segments.append((va, offset, length))

    def descriptor(address):
        for va, offset, length in segments:
            if va <= address and address + 24 <= va + length:
                return struct.unpack_from(">QQQ", image, offset + address - va)
        raise ValueError(f"OPD {address:#x} is outside the ELF's initialized segments")

    definitions = re.findall(
        r"^#define\s+(DS5K_OPD_\w+)\s+DS5K_K\((0x[0-9a-fA-F]+)\).*?FUN_([0-9a-fA-F]+)",
        header_path.read_text(), re.M)
    all_names = re.findall(r"^#define\s+(DS5K_OPD_\w+)\s+", header_path.read_text(), re.M)
    if len(definitions) != len(all_names) or not definitions:
        raise ValueError("An OPD lacks a literal address / expected FUN_ annotation")
    lines = []
    for name, offset, function in definitions:
        try:
            code, toc, environment = descriptor(BASE + int(offset, 16))
        except ValueError as error:
            raise ValueError(f"{name}: {error}") from None
        if code != BASE + int(function, 16) or toc != BASE + 0x34fbb0 or environment:
            raise ValueError(f"{name}: descriptor does not match FUN_{function} / kernel TOC")
        lines.append(f"{name}: {offset} -> FUN_{function}, TOC 0x34FBB0 OK")
    return lines


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path)
    parser.add_argument("--header", type=Path,
                        default=Path(__file__).resolve().parents[1] / "src/kernel/ds5k.h")
    args = parser.parse_args()
    try:
        lines = verify(args.elf, args.header)
    except (OSError, ValueError, struct.error) as error:
        print(f"FAIL firmware descriptors: {error}", file=sys.stderr)
        return 1
    print("\n".join(lines))
    print(f"PASS {len(lines)} firmware OPD descriptors")
    return 0


if __name__ == "__main__":
    sys.exit(main())
