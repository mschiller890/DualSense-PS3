#!/usr/bin/env python3
"""Reject executable sections omitted by the kernel's .text-only packaging."""
import argparse
from pathlib import Path
import re
import struct
import sys


def verify(elf, header, limit_name, code=None, image=None):
    data = elf.read_bytes()
    if len(data) < 64 or data[:6] != b"\x7fELF\x02\x02":
        raise ValueError("expected a big-endian ELF64 payload")
    if struct.unpack_from(">H", data, 18)[0] != 21:
        raise ValueError("expected PowerPC64")
    shoff = struct.unpack_from(">Q", data, 40)[0]
    shsize, count, names_index = struct.unpack_from(">HHH", data, 58)
    if shsize != 64 or not count or names_index >= count:
        raise ValueError("invalid ELF section table")
    if shoff + count * shsize > len(data):
        raise ValueError("truncated ELF section table")
    sections = [struct.unpack_from(">IIQQQQIIQQ", data, shoff + i * shsize)
                for i in range(count)]
    names_section = sections[names_index]
    names = data[names_section[4]:names_section[4] + names_section[5]]
    text = None
    for section in sections:
        name_off, kind, flags, address, offset, size, *_ = section
        if name_off >= len(names):
            raise ValueError("invalid section name")
        name = names[name_off:].split(b"\0", 1)[0].decode("ascii")
        if size and flags & 2 and flags & 4 and name != ".text":
            raise ValueError(f"executable section {name} is omitted by .text-only packaging")
        if name == ".text":
            if text is not None or kind != 1 or flags & 6 != 6 or address != 0:
                raise ValueError("expected one executable .text section at address zero")
            if not size or offset + size > len(data):
                raise ValueError("empty/truncated .text section")
            text = data[offset:offset + size]
    if text is None:
        raise ValueError("missing .text section")
    definitions = dict(re.findall(
        r"^#define\s+(\w+)\s+(0x[0-9A-Fa-f]+|\d+)\b", header.read_text(), re.M))
    limit = int(definitions[limit_name], 0)
    if len(text) > limit:
        raise ValueError(f"code {len(text):#x} exceeds {limit_name} {limit:#x}")
    if code is not None and code.read_bytes() != text:
        raise ValueError("raw code differs from the ELF .text section")
    if image is not None:
        packed = image.read_bytes()
        if len(packed) != int(definitions["DS5K_BIN_SIZE"], 0):
            raise ValueError("packed payload is not DS5K_BIN_SIZE bytes")
        if packed[:len(text)] != text:
            raise ValueError("packed payload omits or changes executable bytes")
        if any(packed[len(text):limit]):
            raise ValueError("nonzero padding before the code limit")
    return len(text)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path)
    parser.add_argument("--header", type=Path,
                        default=Path(__file__).resolve().parents[1] / "src/kernel/ds5k.h")
    parser.add_argument("--limit", default="DS5K_CTX_OFF")
    parser.add_argument("--code", type=Path)
    parser.add_argument("--image", type=Path)
    args = parser.parse_args()
    try:
        size = verify(args.elf, args.header, args.limit, args.code, args.image)
    except (OSError, ValueError, KeyError, UnicodeError, struct.error) as error:
        print(f"FAIL payload packaging: {error}", file=sys.stderr)
        return 1
    print(f"PASS payload packaging: {args.elf.name}, {size:#x} executable bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
