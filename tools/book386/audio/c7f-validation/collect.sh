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
for name in c7f-capture c7f-rtc-raw-stage c7f-rtc-live-stage c7f-rtc-window-stage c7f-pit-live-stage c7f-pit22-live-stage c7f-endurance c7f-full22-stage c7f-pressure c7f-pressure-audio-stage c7f-pressure-work c7f-regression c7f-kernel-stage c7f-rtc-watchdog-stage c7f-pit-watchdog-stage c7f-pio-lifecycle-stage c7f-swap-audit c7f-sysdiag c7e-storage c7e-storage-stage c7e-storage-before c7e-storage-after c7e-decode c7e-decode-stage c7e-decode-before c7e-decode-after c7e-raw c7e-raw-stage c7e-raw-heartbeat c7e-rtc c7e-rtc-stage c7e-rtc-heartbeat c7e-pit c7e-pit-stage c7e-pit-heartbeat c7e-pressure c7e-pressure-stage c7e-pressure-heartbeat c7e-pressure-work c7e-regression c7e-regression-stage c7e-regression-heartbeat c7e-sysdiag c7d-storage c7d-storage-stage c7d-storage-heartbeat c7d-raw c7d-raw-stage c7d-raw-heartbeat c7d-rtc c7d-rtc-stage c7d-rtc-heartbeat c7d-pit c7d-pit-stage c7d-pit-heartbeat c7d-pressure c7d-pressure-stage c7d-pressure-heartbeat c7d-pressure-work c7d-regression c7d-regression-stage c7d-regression-heartbeat covoxautotest covox-stage covox-time covoxvalidate kerneltest covoxfulltest covox-recovery covox-capture covox-parallel-audio covox-parallel-work; do
    printf '\n=== %s.log ===\n' "$name"
    debugfs -R "cat /var/tmp/$name.log" "$loop" > "$tmp" 2>/dev/null
    if [[ -s "$tmp" ]]; then cat "$tmp"; else echo "No $name log found"; fi
done
