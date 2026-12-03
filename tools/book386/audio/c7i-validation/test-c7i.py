#!/usr/bin/env python3
"""Host-only synthetic timing regressions; never claims hardware validation."""
import tempfile, subprocess, sys, wave
from pathlib import Path
from importlib.util import spec_from_file_location,module_from_spec
import numpy as np
from scipy import signal
base=Path(__file__).resolve().parent
spec=spec_from_file_location('analyzer',base/'analyze-c7i.py'); a=module_from_spec(spec);spec.loader.exec_module(a)
f=a.f;sr=48000;rng=np.random.default_rng(386)

def synth(mode,stretch=1.,missing=None,distort=False):
    rate,pit=f.MODES[mode];actual=1193182/(146 if rate==8192 else 54) if pit else rate
    period=round(f.PERIOD*rate/actual*stretch*sr);n=round(f.PULSE*rate/actual*stretch*sr);t=np.arange(n)/sr
    marker=11000*(.65*np.sin(2*np.pi*440*t/stretch)+.35*np.sin(2*np.pi*970*t/stretch))
    if distort: marker=np.clip(marker,-3500,3500)+1400*np.sin(2*np.pi*1450*t)
    marker*=np.minimum(1,np.minimum(t/.025,(t[-1]-t)/.025));block=np.r_[marker,np.zeros(period-n)]
    chunks=[np.zeros(sr*2)]+[np.zeros(period) if i==missing else block for i in range(f.MARKERS)]+[np.zeros(sr*6)]
    return np.concatenate(chunks)

def write(p,x):
    with wave.open(str(p),'wb') as w:w.setparams((1,2,sr,0,'NONE','not compressed'));w.writeframes(np.clip(x,-32768,32767).astype('<i2').tobytes())

with tempfile.TemporaryDirectory() as d:
    d=Path(d);f.main(d);cap=d/'capture.wav'
    for m in tuple(m for m in f.MODES if not m.endswith('raw-cached')):
        assert (d/f'c7g-{m}.wav').read_bytes()==(d/'c7g-reference.wav').read_bytes()
        assert (d/f'c7g-{m}.wav').stat().st_ino!=(d/'c7g-reference.wav').stat().st_ino
    print('PASS distinct live fixture inodes, identical PCM source bytes')
    for mode,stretch in zip(f.MODES,[1.,1.11,1.03,1.,1.06,.99,1.08,1.01,1.02]):
        x=synth(mode,stretch,distort=True);write(cap,x+rng.normal(0,30,len(x)));y,clock=a.load(cap);spans,_,_=a.detect(y,clock);res,err=a.measure(spans,mode);assert not err,(mode,err);_,interval,_,expected=res;measured=np.mean(interval)/expected;assert abs(measured-stretch)<.002,(mode,measured,stretch);print(f'PASS {mode}: stretch {stretch:.3f}, measured {measured:.5f}, distorted + noise')
    x=np.concatenate([synth(m,1.04,distort=True) for m in f.MODES]);write(cap,x);assert a.main(cap,'all')==0
    write(cap,synth('rtc-window',missing=3));assert a.main(cap,'rtc-window')==2
    write(cap,np.zeros(sr*20));assert a.main(cap,'pit22-raw-cached')==2
    write(cap,np.concatenate([synth('pit22-raw-cached'),synth('rtc-expanded')]));assert a.main(cap,'pit22-raw-cached')==2
    # Reject implausible intervals and lengths even if the marker count is right.
    assert a.measure([(i*1.,i*1.+.5) for i in range(8)],'pit22-raw-cached')[0] is None
    print('PASS missing, silent, ambiguous and implausible marker trains rejected')
