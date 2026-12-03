#!/usr/bin/env bash
# Record emulator audio via the selected PulseAudio/PipeWire monitor.
set -euo pipefail
[[ $# -ge 1 && $# -le 2 ]] || { echo 'Usage: bash capture-host.sh output.wav [seconds, default 90]'; exit 2; }
command -v pactl >/dev/null && command -v ffmpeg >/dev/null || { echo 'Install pulseaudio-utils and ffmpeg on Pop!_OS'; exit 2; }
base=$(cd -- "$(dirname -- "$0")" && pwd)
monitor="${COVOX_MONITOR:-$(pactl get-default-sink).monitor}"
pactl list short sources | awk '{print $2}' | grep -Fxq "$monitor" || { echo "Monitor $monitor unavailable. Check pactl list short sources."; exit 2; }
[[ ! -e "$1" ]] || { echo 'Output exists'; exit 2; }
echo 'Start covoxautotest --capture inside the guest now. Mute unrelated host audio.'
ffmpeg -hide_banner -n -f pulse -i "$monitor" -t "${2:-90}" -ac 1 -ar 48000 -c:a pcm_s16le "$1"
if python3 -c 'import numpy, scipy' 2>/dev/null; then
 python3 "$base/analyze-capture.py" "$1" | tee "$1.analysis.txt"
else
 echo "Capture saved. Install python3-numpy python3-scipy, then run python3 $base/analyze-capture.py '$1'"
fi
