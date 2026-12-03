#!/usr/bin/env bash
# Pause 86Box before invoking. Read-only extraction from temporary image copy.
set -euo pipefail
[[ $EUID == 0 && $# == 1 ]] || { echo 'Usage: sudo bash collect-live.sh PAUSED_IMAGE.img' >&2; exit 2; }
base=$(cd -- "$(dirname -- "$0")" && pwd)
image=$(realpath -e -- "$1")
[[ -f "$image" && -z $(losetup -j "$image") ]] || { echo 'Invalid image or image attached to a loop device.' >&2; exit 2; }
work=$(mktemp -d "$(dirname "$image")/.c7h-snapshot.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
cp --reflink=auto --sparse=always -- "$image" "$work/snapshot.img"
bash "$base/collect.sh" "$work/snapshot.img"
echo '=== Live snapshot: unflushed guest data may be absent ==='
