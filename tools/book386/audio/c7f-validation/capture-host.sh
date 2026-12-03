#!/usr/bin/env bash
set -euo pipefail
[[ $# -ge 1 && $# -le 2 ]] || { echo 'Usage: bash capture-host.sh capture.wav [seconds, default 240]'; exit 2; }
base=$(cd -- "$(dirname -- "$0")" && pwd)
command -v pactl >/dev/null && command -v ffmpeg >/dev/null || { echo 'Install pulseaudio-utils and ffmpeg'; exit 2; }
python3 -c 'import numpy, scipy' || { echo 'Install python3-numpy python3-scipy'; exit 2; }
monitor="${COVOX_MONITOR:-$(pactl get-default-sink).monitor}"
pactl list short sources | awk '{print $2}' | grep -Fxq "$monitor" || { echo "Monitor $monitor unavailable"; exit 2; }
[[ ! -e "$1" ]] || { echo 'Output exists; choose a new filename'; exit 2; }
echo 'Start covoxautotest inside Fiwix now; mute unrelated host audio. Recording runs for the selected host duration.'
ffmpeg -hide_banner -n -f pulse -i "$monitor" -t "${2:-240}" -ac 1 -ar 48000 -c:a pcm_s16le "$1"
python3 "$base/analyze-c7f.py" "$1" | tee "$1.analysis.txt"
