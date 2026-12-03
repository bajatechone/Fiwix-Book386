#!/usr/bin/env python3
"""Synthetic host capture with known clock drift. Verify analyzer, not hardware."""
import sys,wave,tempfile
from pathlib import Path
import numpy as np
from importlib.util import spec_from_file_location,module_from_spec
spec=spec_from_file_location('analyzer',Path(__file__).with_name('analyze-c7f.py'));a=module_from_spec(spec);spec.loader.exec_module(a)
p=Path(sys.argv[1]);sr=48000
chunks=[np.zeros(sr*2,dtype=np.int16)]; stretches=[1.,1.10,1.05,1.,1.]
for (name,rate,f0,f1),stretch in zip(a.f.MODES,stretches):
    file=p/f'c7f-{name}.wav'
    if name=='rtc-raw': assert len((p/f'c7f-{name}.raw').read_bytes())==24*rate
    else:
        with wave.open(str(file),'rb') as w: assert (w.getnframes(),w.getframerate(),w.getnchannels(),w.getsampwidth())==(24*44100,44100,2,2)
    actual=1193182/(146 if rate==8192 else 54) if name.startswith('pit') else rate
    v=a.f.samples(rate,f0,f1);t=np.arange(round(len(v)*sr/actual*stretch))*actual/sr/stretch
    marker=np.round(15000*np.interp(t,np.arange(len(v)),v)).astype(np.int16);period=round(2*rate/actual*stretch*sr)
    block=np.r_[marker,np.zeros(period-len(marker),dtype=np.int16)];chunks.extend([np.tile(block,12),np.zeros(sr*3,dtype=np.int16)])
with tempfile.TemporaryDirectory() as d:
    dest=Path(d)/'capture.wav';x=np.concatenate(chunks)
    with wave.open(str(dest),'wb') as w:w.setparams((1,2,sr,0,'NONE','not compressed'));w.writeframes(x.astype('<i2').tobytes())
    y,r=a.load(dest);after=0
    for (name,rate,f0,f1),stretch in zip(a.f.MODES,stretches):
        result=a.train(y,r,name,rate,f0,f1,after);assert result is not None,name
        _,times,score,expected=result;measured=np.mean(np.diff(times))/expected;assert abs(measured-stretch)<.001,(name,measured,stretch);after=times[-1]+.5
        print(f'PASS synthetic capture {name}: known stretch {stretch:.3f}, measured {measured:.5f}, median corr {np.median(score):.3f}')
print('PASS: five known-duration synthetic marker trains; hardware timing still unverified')
