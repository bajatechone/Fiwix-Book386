#!/usr/bin/env bash
set -euo pipefail
[[ $# -ge 1 && $# -le 3 ]] || { echo 'Usage: bash capture-host.sh capture.wav [mode, default all] [seconds]'; exit 2; }
base=$(cd -- "$(dirname -- "$0")" && pwd); mode=${2:-all}
case "$mode" in all) default=420;; rtc-window|rtc-expanded|pit-window|pit-expanded|pit22-window|pit22-expanded|pit-cached|pit22-cached|pit22-raw-cached) default=75;; *) exit 2;; esac
command -v pactl >/dev/null && command -v ffmpeg >/dev/null || { echo 'Install pulseaudio-utils and ffmpeg'; exit 2; }
python3 -c 'import numpy, scipy' || { echo 'Install python3-numpy python3-scipy'; exit 2; }
monitor=${COVOX_MONITOR:-$(pactl get-default-sink).monitor}; pactl list short sources | awk '{print $2}' | grep -Fxq "$monitor" || { echo "Monitor unavailable: $monitor"; exit 2; }
[[ ! -e "$1" && ! -e "$1.analysis.txt" ]] || { echo 'Choose a new filename'; exit 2; }
echo "Start covoxitest $mode inside Fiwix now. Mute other host audio."
ffmpeg -hide_banner -n -f pulse -i "$monitor" -t "${3:-$default}" -ac 1 -ar 48000 -c:a pcm_s16le "$1"
python3 "$base/analyze-c7i.py" "$1" "$mode" | tee "$1.analysis.txt"
