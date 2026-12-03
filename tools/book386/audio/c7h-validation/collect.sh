#!/usr/bin/env bash
# Read a powered-off Fiwix image; no mount or filesystem modification.
set -euo pipefail
[[ $EUID == 0 && $# == 1 ]] || { echo 'Usage: sudo bash collect-covox-kerneltest.sh IMAGE.img' >&2; exit 2; }
image=$(realpath -- "$1"); [[ -f "$image" ]] || exit 2
command -v debugfs >/dev/null || { echo 'Install e2fsprogs on the host.' >&2; exit 2; }
[[ -z $(losetup -j "$image") ]] || { echo 'Image already attached; detach it first.' >&2; exit 2; }
layout=$(python3 - "$image" <<'PY'
import os, struct, sys
with open(sys.argv[1], 'rb') as f:
    mbr=f.read(512); size=os.fstat(f.fileno()).st_size
if len(mbr)!=512 or mbr[510:512]!=b'\x55\xaa': sys.exit('Invalid MBR')
entry=mbr[462:478]; start,count=struct.unpack_from('<II',entry,8)
if entry[4]!=0x83 or not start or not count or (start+count)*512>size: sys.exit('Invalid root partition')
print(start*512,count*512)
PY
)
read -r off size <<< "$layout"
loop=''; tmp=$(mktemp)
cleanup(){ if [[ -n "$loop" ]]; then losetup -d "$loop"; fi; rm -f -- "$tmp"; }
trap cleanup EXIT
loop=$(losetup --find --show --read-only --offset "$off" --sizelimit "$size" "$image")
printf '=== image: %s ===\n' "$(basename "$image")"
printf '=== build label ===\n'; debugfs -R 'cat /var/tmp/perf-build-label' "$loop" 2>/dev/null
for name in c7h-all c7h-rtc-raw c7h-rtc-raw-stage c7h-rtc-live c7h-rtc-live-stage c7h-rtc-window c7h-rtc-window-stage c7h-pit-raw c7h-pit-raw-stage c7h-pit-live c7h-pit-live-stage c7h-pit22-raw c7h-pit22-raw-stage c7h-pit22-live c7h-pit22-live-stage c7h-pit-window c7h-pit-window-stage c7h-pit22-window c7h-pit22-window-stage c7h-swap-audit c7h-validation c7h-full22-stage c7h-crc-audio-stage c7h-pressure-audio-stage c7h-pressure-work c7h-crc-stage c7h-kernel-stage c7h-rtc-watchdog-stage c7h-pit-watchdog-stage c7h-pio-lifecycle-stage c7h-pit-lifecycle-stage c7f-sysdiag; do
    printf '\n=== %s.log ===\n' "$name"
    debugfs -R "cat /var/tmp/$name.log" "$loop" > "$tmp" 2>/dev/null
    if [[ -s "$tmp" ]]; then cat "$tmp"; else echo "No $name log found"; fi
done
