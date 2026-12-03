#!/usr/bin/env python3
import math, pathlib, struct, sys, wave
p=pathlib.Path(sys.argv[1]); p.mkdir(parents=True, exist_ok=True)
with wave.open(str(p/'c7-reference.wav'),'wb') as w:
    w.setparams((2,2,44100,0,'NONE','not compressed'))
    w.writeframes(b''.join(struct.pack('<hh',round(20000*math.sin(2*math.pi*440*i/44100)),round(16000*math.sin(2*math.pi*660*i/44100))) for i in range(264600)))
