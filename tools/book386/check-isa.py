#!/usr/bin/env python3
"""Check the linked Book386 kernel for selected instructions newer than i386."""
import argparse
from pathlib import Path
import re
import struct
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("kernel", type=Path)
args = parser.parse_args()

with args.kernel.open("rb") as binary:
    boot_area = binary.read(8192)
header = boot_area[:20]
if not header.startswith(b"\x7fELF\x01\x01\x01") or header[18:20] != b"\x03\x00":
    raise SystemExit("Expected a little-endian ELF32 Intel 80386 kernel")
if header[16:18] != b"\x02\x00":
    raise SystemExit("Expected a linked kernel executable")

multiboot_magic = 0x1BADB002
for offset in range(0, len(boot_area) - 11, 4):
    magic, flags, checksum = struct.unpack_from("<III", boot_area, offset)
    if magic == multiboot_magic and (magic + flags + checksum) % (1 << 32) == 0:
        break
else:
    raise SystemExit("Expected a valid Multiboot v1 header in the first 8 KiB")

undefined = subprocess.check_output(["nm", "-u", args.kernel], text=True)
if undefined.strip():
    raise SystemExit(f"Unresolved symbols in kernel\n{undefined}")

unsupported = re.compile(
    r"^(?:cmov[a-z]*|bswap|cmpxchg(?:8b|16b)?|xadd|endbr(?:32|64)|sysenter|sysexit"
    r"|pause|ud2|fxsave|fxrstor|lfence|mfence|sfence)$"
)
instruction = re.compile(r"^\s*[0-9a-f]+:\s+(?:[0-9a-f]{2}\s+)+(.+)$")
prefixes = {"lock", "rep", "repz", "repnz", "data16", "addr16", "bnd", "notrack"}
disassembly = subprocess.check_output(["objdump", "-d", "-w", "-M", "intel", args.kernel], text=True)
bad = []
for line in disassembly.splitlines():
    match = instruction.match(line)
    if match:
        words = match[1].split()
        opcode = next((word for word in words if word not in prefixes), "")
        if unsupported.fullmatch(opcode):
            bad.append(line.strip())

if bad:
    raise SystemExit("Unexpected instructions in kernel\n" + "\n".join(bad))

print("ELF32/i386, Multiboot v1, no unresolved symbols, selected instruction audit passed.")
