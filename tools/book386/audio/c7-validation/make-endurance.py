#!/usr/bin/env python3
"""Generate only synthetic fixtures and a local optional private excerpt."""
import sys, math, wave, struct
from pathlib import Path
p,m=map(Path,sys.argv[1:]);p.mkdir(parents=True,exist_ok=True);m.mkdir(parents=True,exist_ok=True)
with wave.open(str(p/'c7-reference.wav'),'rb') as r:
    assert (r.getframerate(),r.getnchannels(),r.getsampwidth(),r.getnframes())==(44100,2,2,264600)
    data=r.readframes(264600)
def save_wav(path,data):
    with wave.open(str(path),'wb') as w:
        w.setparams((2,2,44100,0,'NONE','not compressed'));w.writeframes(data)
save_wav(p/'c7c-endurance.wav',data*5)
for rate in (8192,22050):
    raw=(p/f'c7-ref-{rate}.raw').read_bytes();assert len(raw)==6*rate
    (p/f'c7c-long-{rate}.raw').write_bytes(raw*15)
# 30-second real music excerpt, when available. Never leaves the clone.
private=p/'goa44k.wav'; excerpt=p/'c7c-music.wav';excerpt.unlink(missing_ok=True)
meta=p/'c7c-full-frames';meta.unlink(missing_ok=True)
if private.is_file():
    try:
        with wave.open(str(private),'rb') as r:
            if (r.getframerate(),r.getnchannels(),r.getsampwidth(),r.getcomptype())!=(44100,2,2,'NONE') or r.getnframes()<1323000: raise ValueError('need at least 30 s of 44.1 kHz stereo PCM16')
            frames=r.getnframes();data=r.readframes(1323000)
        if len(data)!=5292000: raise ValueError('truncated WAV')
        save_wav(excerpt,data)
        if frames <= 44100*840: meta.write_text(str(frames)+"\n")
    except (OSError,ValueError,wave.Error,EOFError) as exc: print('Private excerpt skipped:',exc)
# Eight chirps separated by exactly one nominal second; distinct frequency
# bands distinguish playback modes. The same reference is used at host side.
modes=[('rtc8192',8192,400,1100),('pit8192',8192,1250,2100),('pit11025',11025,550,1550),('pit16000',16000,1800,750),('pit22050',22050,2100,1200)]
for name,rate,f0,f1 in modes:
    n=round(rate*.18); marker=bytearray()
    for i in range(n):
        t=i/rate;env=math.sin(math.pi*i/(n-1))**2
        marker.append(round(128+100*env*math.sin(2*math.pi*(f0*t+(f1-f0)*t*t/(2*.18)))))
    raw=(bytes(marker)+bytes([128])*(rate-n))*8
    (p/f'c7c-clock-{name}.raw').write_bytes(raw)
# Original 12 second SMF, single channel, no external copyrighted media.
# 120 bpm, 96 PPQN, 24 half-second notes; each note has a short gap.
def vlq(x):
    a=[x&127];x>>=7
    while x:a.append((x&127)|128);x>>=7
    return bytes(reversed(a))
track=bytearray(b'\x00\xff\x51\x03\x07\xa1\x20\x00\xc0\x00')
for i,n in enumerate([60,64,67,72,69,65,62,67]*3):
    track+=vlq(0 if i==0 else 12)+bytes([0x90,n,76])+vlq(84)+bytes([0x80,n,0])
track+=vlq(12)+b'\xff\x2f\x00'
(m/'c7c-duplex.mid').write_bytes(b'MThd'+struct.pack('>IHHH',6,0,1,96)+b'MTrk'+struct.pack('>I',len(track))+track)
