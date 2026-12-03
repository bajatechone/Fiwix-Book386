#!/usr/bin/env python3
"""Original synthetic marker trains: 24 seconds, 12 markers, no private music."""
import math, struct, sys, wave
from pathlib import Path
MODES=(('rtc-raw',8192,420,1180),('rtc-live',8192,650,1580),('rtc-window',8192,1700,520),('pit-live',8192,1250,2350),('pit22-live',22050,2800,1050))
SECONDS=24
INTERVAL=2
MARKER=.24

def samples(rate,f0,f1):
    n=round(rate*MARKER)
    return [math.sin(math.pi*i/(n-1))**2*math.sin(2*math.pi*(f0*i/rate+(f1-f0)*(i/rate)**2/(2*MARKER))) for i in range(n)]

def main(p):
    p.mkdir(parents=True,exist_ok=True)
    for name,rate,f0,f1 in MODES:
        if name=='rtc-raw':
            m=bytes(round(128+100*v) for v in samples(rate,f0,f1)); (p/f'c7f-{name}.raw').write_bytes((m+bytes([128])*(rate*INTERVAL-len(m)))*(SECONDS//INTERVAL))
        else:
            sr=44100;m=b''.join(struct.pack('<hh',round(25600*v),round(25600*v)) for v in samples(sr,f0,f1)); block=m+bytes(sr*INTERVAL*4-len(m))
            with wave.open(str(p/f'c7f-{name}.wav'),'wb') as w:
                w.setparams((2,2,sr,0,'NONE','not compressed'))
                w.writeframes(block*(SECONDS//INTERVAL))
if __name__=='__main__':main(Path(sys.argv[1]))
