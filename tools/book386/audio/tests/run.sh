#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
scratch=$(mktemp -d); trap 'rm -rf "$scratch"' EXIT
cc -O2 -Wall -Wextra -Werror tests/test-engine.c -o "$scratch/engine"
"$scratch/engine"
cc -O2 -Wall -Wextra -Werror tests/test-bank.c -o "$scratch/bank"
"$scratch/bank"
cc -O2 -Wall -Wextra -Werror tests/test-four.c -o "$scratch/four"
"$scratch/four"
cc -DHOST -O2 -Wall -Wextra -Werror src/midiplay.c -o "$scratch/player"
for f in "$@"; do for mode in default --2op --max-4op; do echo "=== $mode ==="; if [[ $mode == default ]]; then "$scratch/player" --check "$f"; else "$scratch/player" --check "$mode" "$f"; fi; done; done
python3 - "$scratch" <<'PY'
import struct,sys,pathlib
p=pathlib.Path(sys.argv[1]); head=b'MThd'+struct.pack('>IHHH',6,0,1,480)
for name,track in {'truncated':b'\0\x90\x40','invalid-vlq':b'\x81'*5,'missing-eot':b'\0\x90\x40\x40','invalid-running-status':b'\0\x40\x40','bad-eot':b'\0\xff\x2f\x01\x00','zero-tempo':b'\0\xff\x51\x03\0\0\0\0\xff\x2f\0'}.items():
 (p/(name+'.bad')).write_bytes(head+b'MTrk'+struct.pack('>I',len(track))+track)
PY
for f in "$scratch"/*.bad; do if "$scratch/player" --check "$f"; then echo "Unexpected acceptance: $f"; exit 1; fi; done
echo 'PASS: malformed MIDI rejection'
