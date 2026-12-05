#!/usr/bin/env bash
# Build static i386 test programs for the Fiwix guest.
set -euo pipefail

if [[ $# != 1 ]]; then
    printf 'Usage: %s OUTPUT_DIR\n' "$0" >&2
    exit 2
fi

book386=$(cd -- "$(dirname -- "$0")" && pwd)
x87="$book386/x87/tests"
capture="$book386/x87/conformance"
output="$1/bin"
mkdir -p -- "$output"
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT

for name in iopermtest kernelbench mempressure swapctl swappressure opltest ossplay; do
    gcc -m32 -march=i386 -O2 -ffreestanding -fno-pie -fno-stack-protector \
        -nostdlib -no-pie -static -Wl,--build-id=none \
        "$book386/guest/start.S" "$book386/guest/$name.c" -o "$output/$name"
done

for name in covoxplay covoxtest; do
    extra=(); [[ $name == covoxtest ]] && extra=(-DCOVOX_TEST)
    gcc -m32 -march=i386 -O2 -ffreestanding -fno-pie -fno-stack-protector \
        -fno-builtin -nostdlib -no-pie -static -Wl,--build-id=none "${extra[@]}" \
        "$book386/guest/start.S" "$book386/guest/covoxplay.c" -o "$output/$name"
done

# The fixed integer workload used in the C5/C6 guest benchmarks.
gcc -m32 -march=i386 -O2 -ffreestanding -fno-pie -fno-stack-protector \
    -fno-builtin -nostdlib -no-pie -static -Wl,--build-id=none -DEXPECTED=0xd8e1b4d9U \
    "$book386/guest/start.S" "$book386/guest/covoxbench.c" -o "$output/covoxbench"

# C7 recovery and storage diagnostics.
for name in c7read covoxrecover covoxbench-short; do
    extra=(); [[ $name != covoxbench-short ]] || extra=(-DEXPECTED=0x569f2e89)
    gcc -m32 -march=i386 -O2 -ffreestanding -fno-pie -fno-stack-protector \
        -nostdlib -no-pie -static -Wl,--build-id=none "${extra[@]}" \
        "$book386/guest/start.S" "$book386/guest/$name.c" -o "$output/$name"
done
install -m 755 "$book386/audio/c7-validation/guest/bin/"* "$output/"
install -m 755 "$book386/audio/c7f-validation/guest/bin/"* "$output/"
python3 "$book386/audio/c7f-validation/make-c7f-fixtures.py" "$1/share/audio"
install -m 755 "$book386/audio/c7h-validation/guest/bin/"* "$output/"
python3 "$book386/audio/c7h-validation/make-fixtures.py" "$1/share/audio"

for source in "$x87"/x87-*.S; do
    name=$(basename "$source" .S)
    [[ $name == x87-pending-probe ]] && continue
    as --32 -I "$x87" -o "$scratch/x87.o" "$source"
    ld -m elf_i386 -o "$output/$name" "$scratch/x87.o"
done
pending=(invalid denormal precision overflow underflow)
for number in ${!pending[@]}; do
    as --32 --defsym "CASE=$number" -o "$scratch/x87.o" "$x87/x87-pending-probe.S"
    ld -m elf_i386 -o "$output/x87-pending-${pending[number]}" "$scratch/x87.o"
done

case_count=$(python3 -c 'import json, sys; print(len(json.load(open(sys.argv[1]))["cases"]))' \
    "$capture/manifest.json")
as --32 -I "$capture" --defsym DOS=0 --defsym NATIVE64=0 --defsym "CASE_COUNT=$case_count" \
    -o "$scratch/x87.o" "$capture/capture.S"
ld -m elf_i386 -o "$output/x87-capture" "$scratch/x87.o"

install -m 755 "$book386/guest"/{consoletest,kerneltest,memtest,swaptest} \
    "$x87"/{x87test,x87conformance} "$output/"
audio="$book386/audio"
gcc -m32 -march=i386 -O2 -ffreestanding -fno-pie -fno-stack-protector \
    -fno-builtin -nostdlib -no-pie -static -Wl,--build-id=none \
    "$audio/src/start.S" "$audio/src/midiplay.c" -o "$output/midiplay"
python3 "$audio/tools/make-audition.py" "$1/share/midi"
printf 'Guest programs written to %s\n' "$output"
