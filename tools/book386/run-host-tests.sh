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
              fs/buffer-slab.inc fs/clean-buffers.inc fs/cache-policy.inc; do
    ln -s "$root/$source" "$scratch/"
done
ln -s "$root/include/fiwix/opl3.h" "$scratch/opl3.h"
ln -s "$root/drivers/char/opl3-core.inc" "$scratch/opl3-core.inc"
ln -s "$root/include/fiwix/covox.h" "$scratch/covox.h"
ln -s "$root/drivers/char/covox-core.inc" "$scratch/covox-core.inc"
ln -s "$root/drivers/char/covox-pio.inc" "$scratch/covox-pio.inc"
sed -e '/^#include <fiwix\//d' -e 's/__size_t/size_t/g' "$root/drivers/char/covox.c" > "$scratch/covox-driver.inc"
# Test the VMA teardown path directly from the current kernel.
awk '/^void release_binary\(/ { exit } /^void free_vma_pages\(/ { copying=1 } copying' \
    "$root/mm/mmap.c" > "$scratch/free-vma.inc"
test -s "$scratch/free-vma.inc"

# Extract the real C7 locking and disk paths for their host fixtures.
awk '/^int gbread\(/ { copying=1 } copying && /^\/\* read a single block/ { exit } copying {print}' "$root/fs/buffer.c" > "$scratch/tests/gbread.inc"
awk '/^void lock_resource\(/ {on=1} /^void unlock_resource\(/ {on=0} on' "$root/kernel/sleep.c" > "$scratch/tests/waits.inc"
awk '/^void page_lock\(/ {on=1} /^void page_unlock\(/ {on=0} on' "$root/mm/page.c" >> "$scratch/tests/waits.inc"
awk '/^void run_blk_request\(/ {on=1} on' "$root/drivers/block/blk_queue.c" > "$scratch/tests/queue.inc"
awk '/^static unsigned tab/ {on=1} /^static void report/ {on=0} on' "$book386/guest/c7read.c" > "$scratch/tests/crc.inc"
for source in "$scratch"/tests/test-*.c; do
    name=$(basename "$source" .c)
    gcc -O2 -DNATIVE_TEST -fno-pie -no-pie -I"$root/include" -I"$root/drivers/char" \
        -Wno-int-to-pointer-cast -Wno-pointer-to-int-cast "$source" -o "$scratch/$name"
    if [[ $name == test-covox-player ]]; then
        v="$book386/audio/c7-validation"
        python3 "$v/generate-reference.py" "$scratch/audio"
        python3 "$v/make-fixtures.py" "$scratch/audio"
        for rate in 8192 11025 16000 22050 32000 44100; do
            "$scratch/$name" "$scratch/out" covoxplay -x -r "$rate" -w "$scratch/audio/c7-reference.wav"
            cmp "$scratch/out" "$scratch/audio/c7-ref-$rate.raw"
        done
        "$scratch/$name" "$scratch/out" covoxplay -b -w "$scratch/audio/c7-reference.wav"
        test ! -s "$scratch/out"

        for rate in 8192 22050; do
            COVOX_MOCK_MAX_READ=16384 COVOX_MOCK_FRAGMENT=3001 \
                "$scratch/$name" "$scratch/out" covoxplay -p -k -D -R -r "$rate" -w "$scratch/audio/c7-reference.wav"
            cmp "$scratch/out" "$scratch/audio/c7-ref-$rate.raw"
        done
        COVOX_MOCK_MAX_READ=4096 "$scratch/$name" "$scratch/normal" covoxplay -p -a -d -v 73 -r 22050 -w "$scratch/audio/c7-reference.wav"
        COVOX_MOCK_MAX_READ=16384 "$scratch/$name" "$scratch/out" covoxplay -p -a -R -d -v 73 -r 22050 -w "$scratch/audio/c7-reference.wav"
        cmp "$scratch/out" "$scratch/normal"
        cp "$scratch/audio/c7-reference.wav" "$scratch/truncated.wav"
        truncate -s -1 "$scratch/truncated.wav"
        if "$scratch/$name" "$scratch/out" covoxplay -p -R -w "$scratch/truncated.wav"; then
            echo "Truncated WAV unexpectedly succeeded with read-ahead" >&2
            exit 1
        else
            test "$?" -eq 1
        fi
        if COVOX_MOCK_MAX_READ=0 "$scratch/$name" "$scratch/out" covoxplay -p -R 22050 "$scratch/c7-ref-22050.raw"; then
            echo "The WAV read-ahead option was accepted for raw PCM" >&2
            exit 1
        else
            test "$?" -eq 2
        fi
    else
        "$scratch/$name"
    fi
    printf 'PASS %s\n' "$name"
done

python3 "$book386/host/test-covox-fast.py"
python3 "$book386/host/test-covox-pit.py"
python3 "$book386/host/test-ata-deferred.py"

bash "$book386/x87/tests/run-host.sh" --real "$root/softfloat"

python3 "$book386/audio/tools/make-audition.py" "$scratch/midi"
bash "$book386/audio/tests/run.sh" "$scratch/midi/"*.mid

python3 "$book386/audio/c7-validation/test-c7e-runner.py"

python3 "$book386/audio/c7f-validation/test-c7f-runner.py"

python3 "$book386/audio/c7h-validation/test-runner.py"
