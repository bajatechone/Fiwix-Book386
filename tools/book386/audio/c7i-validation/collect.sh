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
for name in c7i-all c7i-rtc-window c7i-rtc-window-stage c7i-rtc-expanded c7i-rtc-expanded-stage c7i-pit-window c7i-pit-window-stage c7i-pit-expanded c7i-pit-expanded-stage c7i-pit22-window c7i-pit22-window-stage c7i-pit22-expanded c7i-pit22-expanded-stage c7i-pit-cached c7i-pit-cached-stage c7i-pit22-cached c7i-pit22-cached-stage c7i-pit22-raw-cached c7i-pit22-raw-cached-stage c7i-swap-audit c7i-validation c7i-full22-stage c7i-crc-audio-stage c7i-pressure-audio-stage c7i-pressure-work c7i-crc-stage c7i-kernel-stage c7i-rtc-watchdog-stage c7i-pit-watchdog-stage c7i-pio-lifecycle-stage c7i-pit-lifecycle-stage c7f-sysdiag; do
    printf '\n=== %s.log ===\n' "$name"
    debugfs -R "cat /var/tmp/$name.log" "$loop" > "$tmp" 2>/dev/null
    if [[ -s "$tmp" ]]; then cat "$tmp"; else echo "No $name log found"; fi
done
