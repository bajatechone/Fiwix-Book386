#!/usr/bin/env bash
# Install to a new image, never modify the input image or the swap disk.
set -Eeuo pipefail
[[ $EUID -eq 0 && $# -eq 2 ]] || { echo 'Usage: sudo bash install.sh C7F.img NEW.img'; exit 2; }
base=$(cd -- "$(dirname -- "$0")" && pwd)
(cd "$base" && sha256sum -c SHA256SUMS)
orig=$(realpath -- "$1"); target=$(realpath -m -- "$2")
[[ -f "$orig" && ! -e "$target" && ! -L "$target" ]] || { echo 'Input must exist and output must be a new file.'; exit 2; }
# The emulator must be powered off before copying the image.
[[ -z $(losetup -j "$orig") ]] || { echo 'Input image is attached to a loop device; detach it first.'; exit 2; }
M=$(mktemp -d); L=''; tmp=''
cleanup(){
  if mountpoint -q "$M"; then umount "$M" || { echo "Cleanup: unmount $M manually" >&2; return; }; fi
  if [[ -n "$L" ]]; then losetup -d "$L" || { echo "Cleanup: detach $L manually" >&2; return; }; fi
  rmdir "$M"; if [[ -n "$tmp" ]]; then rm -f -- "$tmp"; fi
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
tmp=$(mktemp "${target}.partial.XXXXXX")
cp --reflink=auto --sparse=always -- "$orig" "$tmp"
chown --reference="$orig" "$tmp"; chmod --reference="$orig" "$tmp"
# Map the two MBR partitions directly; avoid asynchronous /dev/loopNpN nodes.
layout=$(python3 - "$tmp" <<'PYMBR'
import os, struct, sys
with open(sys.argv[1], 'rb') as f:
    mbr = f.read(512)
    size = os.fstat(f.fileno()).st_size
if len(mbr) != 512 or mbr[510:512] != b'\x55\xaa':
    sys.exit('Invalid MBR signature')
parts = []
for i in range(4):
    entry = mbr[446 + 16*i:462 + 16*i]
    typ = entry[4]
    start, count = struct.unpack_from('<II', entry, 8)
    if i < 2:
        if typ != 0x83 or not start or not count or (start+count)*512 > size:
            sys.exit('Expected two valid Linux primary partitions in the C7F image')
        parts.append((start*512, count*512))
    elif typ or start or count:
        sys.exit('Unexpected additional MBR partition')
if parts[0][0]+parts[0][1] > parts[1][0]:
    sys.exit('Overlapping or out-of-order partitions')
print(*parts[0], *parts[1])
PYMBR
)
read -r boot_offset boot_size root_offset root_size <<< "$layout"
udevadm settle --timeout=15
# Verify exact parent kernel; the boot partition verified read-only first.
L=$(losetup --find --show --read-only --offset "$boot_offset" --sizelimit "$boot_size" "$tmp")
mount -o ro "$L" "$M"
K="$M/fiwix"; [[ -f "$K" ]] || K="$M/boot/fiwix"
[[ -f "$K" && ! -L "$K" ]] || { echo 'Boot kernel not found.'; exit 2; }
expected=5cd4198889382f4676c3efff58275a5791414cc41473f8e9a651023f17f49fb2
[[ $(sha256sum "$K" | cut -d' ' -f1) == "$expected" ]] || { echo 'Unexpected parent kernel; refusing to mix builds.'; exit 2; }
umount "$M"; losetup -d "$L"; L=''
L=$(losetup --find --show --offset "$root_offset" --sizelimit "$root_size" "$tmp")
mount "$L" "$M"
label=$(cat "$M/var/tmp/perf-build-label")
[[ $label == v047-covox-c7f ]] || { echo "Expected C7F image"; exit 2; }
[[ -c "$M/dev/opl3" && $(stat -c '%t:%T' "$M/dev/opl3") == f0:0 && -f "$M/bin/midiplay" ]] || { echo 'Missing OPL3 device/player.'; exit 2; }
[[ -c "$M/dev/covox" && $(stat -c '%t:%T' "$M/dev/covox") == f1:0 ]] || { echo 'Missing Covox device.'; exit 2; }
mkdir -p "$M/usr/share/audio" "$M/usr/share/midi"
install -m 0755 "$base/guest/bin/covoxgtest" "$M/bin/covoxgtest"
python3 "$base/make-fixtures.py" "$M/usr/share/audio"
sync; umount "$M"; losetup -d "$L"; L=''
# Atomic publication; fails if destination appeared while building.
ln -- "$tmp" "$target"; rm -f -- "$tmp"; tmp=''
echo "Created $target; original image and swap disk untouched."
