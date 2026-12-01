#!/usr/bin/env bash
# Create and validate a small OLD-format ext2 filesystem in an ordinary file.
set -euo pipefail
[[ $# -eq 2 ]] || { echo 'usage: make-fsck-fixture.sh FILE REFERENCE_LOG'; exit 2; }
image=$1; log=$2
[[ ! -e "$image" && ! -e "$log" ]] || { echo 'Fixture output exists';exit 1; }
command -v mke2fs >/dev/null; command -v e2fsck >/dev/null
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
mkdir -p "$D/src/a" "$D/src/b" "$D/src/c"
for i in $(seq 1 192); do
    printf 'Fiwix test inode %s\n' "$i" > "$D/src/a/item-$i"
    ln "$D/src/a/item-$i" "$D/src/b/item-$i"
    if ((i%3==0)); then ln "$D/src/a/item-$i" "$D/src/c/item-$i"; fi
done
truncate -s 4M "$D/fixture.img"
mke2fs -q -F -t ext2 -b 1024 -I 128 -O none -m 0 -N 1024 -d "$D/src" "$D/fixture.img"
e2fsck -fn "$D/fixture.img" > "$D/reference.txt" 2>&1
cp -- "$D/fixture.img" "$image"; cp -- "$D/reference.txt" "$log"
echo "Created clean 4 MiB ext2 regular-file fixture and host reference"
