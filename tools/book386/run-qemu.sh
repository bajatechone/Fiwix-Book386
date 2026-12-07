#!/usr/bin/env bash
# Boot a raw FiwixOS disk for a quick VGA smoke test.
set -euo pipefail

if [[ $# != 1 || ! -f $1 || ! -r $1 ]]; then
    printf 'Run make prepare-image first, or use make run-qemu IMAGE=/path/to/bootable-fiwixos.raw\n' >&2
    exit 1
fi
if ! command -v qemu-system-i386 >/dev/null; then
    printf 'qemu-system-i386 is missing. Run make install-qemu first.\n' >&2
    exit 1
fi

# QEMU escapes a literal comma in option values by doubling it.
image=${1//,/,,}
exec qemu-system-i386 -machine isapc -accel tcg -cpu 486,fpu=off,vme=off,pse=off \
    -m 16 -vga std -nic none \
    -snapshot -drive "file=$image,format=raw,if=ide,index=0" -boot c
