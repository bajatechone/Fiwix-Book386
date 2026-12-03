#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
[[ $# == 1 ]] || { echo 'Usage: bash check.sh PATH_TO_BOOK386_TOOLS (C7I tools/book386 directory)'; exit 2; }
base=$(realpath "$1");scratch=$(mktemp -d);trap 'rm -rf "$scratch"' EXIT
python3 make-fixtures.py "$scratch"
gcc -O2 -g -fsanitize=address,undefined -fno-pie -no-pie "$base/host/test-covox-player.c" -o "$scratch/player"
for rate in 8192 22050; do
 "$scratch/player" "$scratch/out" covoxplay -p -a -r "$rate" -w "$scratch/c7g-reference.wav"
 cmp "$scratch/out" "$scratch/c7g-$rate.raw"
 echo "PASS C7I actual resampler byte match at $rate Hz"
done
python3 test-c7i.py
python3 test-runner.py
python3 test-ata-scope.py "$(realpath "$base/../..")"
for script in install.sh collect.sh collect-live.sh capture-host.sh guest/bin/covoxitest guest/bin/covoxivalidate; do bash -n "$script"; done
printf 'PASS shell syntax\n'
