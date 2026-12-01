#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
python3 generate.py
N=$(python3 -c 'import json; print(len(json.load(open("manifest.json"))["cases"]))')
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
as --32 --defsym DOS=0 --defsym NATIVE64=0 --defsym CASE_COUNT="$N" -o "$T/elf.o" capture.S
ld -m elf_i386 -o x87-capture "$T/elf.o"
as --32 --defsym DOS=1 --defsym NATIVE64=0 --defsym CASE_COUNT="$N" -o "$T/dos.o" capture.S
ld -m elf_i386 -Ttext 0x100 --oformat binary -o X87CAP.COM "$T/dos.o"
[[ $(wc -c <X87CAP.COM) -lt 60000 ]]
if [[ ${1:-} == --native ]]; then
 as --64 --defsym DOS=0 --defsym NATIVE64=1 --defsym CASE_COUNT="$N" -o "$T/native.o" capture.S
 ld -m elf_x86_64 -o "$T/native" "$T/native.o"
 "$T/native" > modern-reference.bin
 [[ $(wc -c <modern-reference.bin) -eq $((220*N)) ]]
fi
sha256sum x87-capture X87CAP.COM manifest.json > SHA256SUMS
