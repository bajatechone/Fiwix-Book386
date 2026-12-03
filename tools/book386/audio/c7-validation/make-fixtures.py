#!/usr/bin/env python3
# Exact same 44.1 kHz source at every output rate, and short raw benchmark.
import sys,wave,struct
from pathlib import Path
p=Path(sys.argv[1])
with wave.open(str(p/'c7-reference.wav'),'rb') as w:
    assert (w.getframerate(),w.getnchannels(),w.getsampwidth())==(44100,2,2)
    data=w.readframes(w.getnframes())
mono=[(l+r+65536)//2 for l,r in struct.iter_unpack('<hh',data)]
for rate in (8192,11025,16000,22050,32000,44100):
    out=bytearray(); fill=acc=0
    for s in mono:
        need=44100-fill
        if rate<need: acc+=s*rate; fill+=rate
        else:
            acc+=s*need;out.append(min(255,((acc+22050)//44100)>>8));fill=rate-need;acc=s*fill
    assert len(out)==len(mono)*rate//44100
    (p/f'c7-ref-{rate}.raw').write_bytes(out)
    with wave.open(str(p/f'c7-ref-{rate}.wav'),'wb') as w:
        w.setnchannels(1);w.setsampwidth(1);w.setframerate(rate);w.writeframes(out)
    if rate in (8192,22050): (p/f'c7-bench-{rate}.raw').write_bytes(out*4)
