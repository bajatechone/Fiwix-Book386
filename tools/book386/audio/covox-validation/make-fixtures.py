#!/usr/bin/env python3
"""Generate synthetic replacement C6 validation fixtures; no music assets."""
import math
import struct
import sys
import wave
from pathlib import Path

if len(sys.argv) != 2:
    sys.exit('Usage: make-fixtures.py OUTPUT_DIRECTORY')
out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
for rate in (8192, 11025, 16000, 22050, 32000, 44100):
    # Repeat a deterministic one-second, integer-frequency tone mixture.
    second = bytes(round(128 + 48*math.sin(2*math.pi*440*i/rate)
                         + 24*math.sin(2*math.pi*660*i/rate)) for i in range(rate))
    (out / f'c6-ref-{rate}.raw').write_bytes(second * 60)
for rate, suffix in ((22050, '22k'), (44100, '44k')):
    second = b''.join(struct.pack('<hh', round(16000*math.sin(2*math.pi*440*i/rate)),
                                  round(16000*math.sin(2*math.pi*660*i/rate))) for i in range(rate))
    with wave.open(str(out / f'c6-reference-{suffix}.wav'), 'wb') as w:
        w.setparams((2, 2, rate, 0, 'NONE', 'not compressed'))
        w.writeframes(second * 6)
