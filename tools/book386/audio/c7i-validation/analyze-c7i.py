#!/usr/bin/env python3
"""Measure marker envelopes on the independent host sample clock.
Reject incomplete/ambiguous trains rather than inventing timing results.
"""
import argparse, wave, sys
from pathlib import Path
import numpy as np
from scipy import signal
from importlib.util import spec_from_file_location,module_from_spec
spec=spec_from_file_location('fixtures',Path(__file__).with_name('make-fixtures.py')); f=module_from_spec(spec);spec.loader.exec_module(f)

def load(path):
    with wave.open(str(path),'rb') as w:
        if w.getsampwidth()!=2 or w.getcomptype()!='NONE':raise ValueError('PCM16 WAV required')
        sr=w.getframerate(); channels=w.getnchannels();x=np.frombuffer(w.readframes(w.getnframes()),dtype='<i2').astype(np.float64).reshape(-1,channels)
    if sr!=48000:raise ValueError('Capture at 48000 Hz')
    if len(x)<sr:raise ValueError('Capture too short')
    # Power, not stereo averaging: avoid cancellation on opposite channels.
    x=signal.sosfilt(signal.butter(2,[200,2200],fs=sr,btype='bandpass',output='sos'),x,axis=0)
    return x,sr

def detect(x,sr):
    hop=sr//100; n=len(x)//hop; power=np.mean(x[:n*hop].reshape(n,hop,-1)**2,axis=(1,2));env=np.sqrt(power)
    floor=float(np.percentile(env,20));level=float(np.percentile(env,95));threshold=max(12.,floor*6.,level*.16)
    if level<threshold*1.4: return [],floor,threshold
    active=env>=threshold
    # Bridge brief gaps (<=50 ms), remove spikes shorter than 100 ms.
    changes=np.flatnonzero(np.diff(np.r_[False,active,False])); spans=[]
    for a,b in zip(changes[::2],changes[1::2]):
        if spans and a-spans[-1][1]<=5:spans[-1][1]=int(b)
        else:spans.append([int(a),int(b)])
    spans=[(a/100,b/100) for a,b in spans if b-a>=10]
    return spans,floor,threshold

def groups(spans):
    result=[]
    for a,b in spans:
        if not result or a-result[-1][-1][0]>4.0:result.append([])
        result[-1].append((a,b))
    return result

def measure(g,mode):
    rate,pit=f.MODES[mode];actual=1193182/(146 if rate==8192 else 54) if pit else rate
    expected=f.PERIOD*rate/actual
    if len(g)!=f.MARKERS:return None,f'{len(g)}/{f.MARKERS} markers'
    t=np.array([a for a,b in g]);width=np.array([b-a for a,b in g]);interval=np.diff(t)
    if np.any(width<.15) or np.any(width>1.0):return None,'unexpected marker width'
    if np.any(interval<expected*.75) or np.any(interval>expected*1.4):return None,'unexpected marker spacing'
    return (t,interval,width,expected),None

def main(path,mode):
    x,sr=load(path);spans,floor,threshold=detect(x,sr);g=groups(spans)
    print(f'C7I host capture: {path.name}; {len(x)/sr:.3f}s; {sr} Hz; envelope resolution 10 ms')
    print(f'Noise floor {floor:.1f}; detection threshold {threshold:.1f}; {len(spans)} candidate markers; {len(g)} trains')
    modes=list(f.MODES) if mode=='all' else [mode]
    if len(g)!=len(modes):
        print('INCONCLUSIVE: unexpected train count. Rerun individual modes; no automatic assignment.')
        print('Detected train sizes:', [len(a) for a in g]);return 2
    ok=0
    for m,train in zip(modes,g):
        result,err=measure(train,m)
        if err: print(f'{m}: INCONCLUSIVE: {err}');continue
        t,interval,width,expected=result;rate,_=f.MODES[m];mean=float(np.mean(interval));drift=100*(mean/expected-1)
        print(f'{m}: {len(t)}/{f.MARKERS} markers; start={t[0]:.3f}s; expected interval={expected:.6f}s; mean={mean:.6f}s')
        print(f'  duration error={drift:+.3f}%; estimated sample rate={rate*f.PERIOD/mean:.2f} Hz; interval variation max from mean={max(abs(interval-mean))*1000:.1f}ms')
        print('  intervals ms: '+', '.join(f'{v*1000:.1f}' for v in interval)+f'; median pulse width={np.median(width)*1000:.1f}ms')
        ok+=1
    print(f'Complete trains: {ok}/{len(modes)}. Envelope timing is not per-IRQ jitter or proof of sound quality.')
    return 0 if ok==len(modes) else 2
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('capture',type=Path);p.add_argument('mode',choices=['all',*f.MODES],default='all',nargs='?');a=p.parse_args()
    try:sys.exit(main(a.capture,a.mode))
    except (ValueError,OSError,wave.Error) as e:print('INCONCLUSIVE:',e,file=sys.stderr);sys.exit(2)
