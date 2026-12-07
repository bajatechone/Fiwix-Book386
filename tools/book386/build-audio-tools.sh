#!/usr/bin/env bash
# Build the standalone audio players using the Fiwix system call ABI.
set -euo pipefail

book386=$(cd -- "$(dirname -- "$0")" && pwd)
if [[ $# != 1 ]]; then
    printf 'Usage: %s OUTPUT_DIR\n' "$0" >&2
    exit 1
fi
output=$1
mkdir -p -- "$output"

flags=(-m32 -march=i386 -msoft-float -mno-mmx -mno-sse -fcf-protection=none
       -O2 -ffreestanding -fno-builtin -fno-pie -fno-stack-protector
       -nostdlib -no-pie -static -Wl,--build-id=none)

for player in ossplay covoxplay; do
    gcc "${flags[@]}" "$book386/guest/start.S" "$book386/guest/$player.c" -o "$output/$player"
done

gcc "${flags[@]}" "$book386/audio/src/start.S" "$book386/audio/src/midiplay.c" -o "$output/midiplay"
