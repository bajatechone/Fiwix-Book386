#!/usr/bin/env bash
# Exercise the kernel algorithms with the archived V047 host fixtures.
set -euo pipefail

book386=$(cd -- "$(dirname -- "$0")" && pwd)
root=$(cd -- "$book386/../.." && pwd)
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT

mkdir "$scratch/tests"
ln -s "$book386/guest" "$scratch/guest"
cp "$book386"/host/test-*.c "$scratch/tests/"
for source in mm/swap-paging.inc mm/swap-slots.inc mm/swap-audit.inc mm/swap-probe.inc \
              fs/buffer-slab.inc fs/clean-buffers.inc; do
    ln -s "$root/$source" "$scratch/"
done
ln -s "$root/include/fiwix/opl3.h" "$scratch/opl3.h"
ln -s "$root/drivers/char/opl3-core.inc" "$scratch/opl3-core.inc"
ln -s "$root/include/fiwix/covox.h" "$scratch/covox.h"
ln -s "$root/drivers/char/covox-core.inc" "$scratch/covox-core.inc"
sed -e '/^#include <fiwix\//d' -e 's/__size_t/size_t/g' "$root/drivers/char/covox.c" > "$scratch/covox-driver.inc"
# Test the VMA teardown path directly from the current kernel.
awk '/^void release_binary\(/ { exit } /^void free_vma_pages\(/ { copying=1 } copying' \
    "$root/mm/mmap.c" > "$scratch/free-vma.inc"
test -s "$scratch/free-vma.inc"

for source in "$scratch"/tests/test-*.c; do
    name=$(basename "$source" .c)
    gcc -O2 -DNATIVE_TEST -fno-pie -no-pie \
        -Wno-int-to-pointer-cast -Wno-pointer-to-int-cast "$source" -o "$scratch/$name"
    "$scratch/$name"
    printf 'PASS %s\n' "$name"
done

python3 "$book386/host/test-covox-fast.py"
python3 "$book386/host/test-covox-pit.py"

bash "$book386/x87/tests/run-host.sh" --real "$root/softfloat"

python3 "$book386/audio/tools/make-audition.py" "$scratch/midi"
bash "$book386/audio/tests/run.sh" "$scratch/midi/"*.mid
