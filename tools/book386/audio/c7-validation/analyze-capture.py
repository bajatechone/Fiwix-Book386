#!/usr/bin/env python3
"""Estimate chirp timing and waveform similarity from a host WAV recording.
Not a per-IRQ trace: DAC/86Box mixer/host audio can each alter the result.
"""
import sys, wave, math
from pathlib import Path
import numpy as np
from scipy import signal
MODES=(('rtc8192',8192,None),('pit8192',8192,146),('pit11025',11025,108),('pit16000',16000,75),('pit22050',22050,54))
ROOT=Path(__file__).resolve().parent/'guest/usr/share/audio'
def load(path):
    with wave.open(str(path),'rb') as w:
        if w.getsampwidth()!=2 or w.getcomptype()!='NONE':raise ValueError('Need uncompressed signed 16-bit WAV; convert with ffmpeg first')
        rate=w.getframerate(); n=w.getnchannels(); x=np.frombuffer(w.readframes(w.getnframes()),dtype='<i2').astype(np.float64).reshape(-1,n).mean(axis=1)
    if not 8000<=rate<=192000 or len(x)<rate:raise ValueError('Invalid recording length or rate')
    return x,rate
def template(mode,rate,div,sr):
    nominal=rate if div is None else 1193182/div
    n=round(rate*.18);raw=np.fromfile(ROOT/f'c7c-clock-{mode}.raw',np.uint8,count=n).astype(float)-128
    # Rational approximation is not required: interpolation on this short
    # chirp is adequate for detection, not a DAC calibration standard.
    t=np.arange(round(n*sr/nominal))*nominal/sr
    a=np.interp(t,np.arange(n),raw);a-=a.mean();return a,rate/nominal

def find(x,sr,tpl,spacing,after):
    n=len(tpl); start=max(0,int(after*sr));x=x[start:];
    if len(x)<n:return None
    corr=signal.correlate(x,tpl,mode='valid',method='fft'); c=np.r_[0,np.cumsum(x)];d=np.r_[0,np.cumsum(x*x)]
    rms=np.maximum(0,d[n:]-d[:-n]-(c[n:]-c[:-n])**2/n)
    # Ignore near silence. Peak score is insensitive to playback volume.
    score=np.abs(corr)/np.sqrt(np.maximum(rms,1.)*np.dot(tpl,tpl)); score[rms<n*4]=0
    peaks,_=signal.find_peaks(score,height=.30,distance=int(.55*sr))
    if score[0]>=.30:peaks=np.r_[0,peaks]
    best=None
    for p in peaks:
        seq=[int(p)]
        for _ in range(7):
            candidates=peaks[(peaks>seq[-1]+.70*sr*spacing)&(peaks<seq[-1]+1.30*sr*spacing)]
            if not len(candidates):break
            q=int(candidates[np.argmax(score[candidates])]);seq.append(q)
        if len(seq)!=8:continue
        qual=float(np.median(score[seq]))
        if best is None or qual>best[0]:best=(qual,seq)
    if best is None:return None
    qual,seq=best;times=(np.array(seq)+start)/sr
    return times,score[seq],qual

def main(path):
    x,sr=load(path);print(f'Host capture: {path.name}; {sr} Hz; {len(x)/sr:.3f} seconds')
    print('Expected eight markers per mode. Correlation is a waveform-similarity proxy; intervals use host sample time.')
    after=0;found=0
    for mode,rate,div in MODES:
        tpl,spacing=template(mode,rate,div,sr);result=find(x,sr,tpl,spacing,after)
        if result is None:print(f'{mode}: NOT MEASURED (no complete marker train)');continue
        times,scores,qual=result; intervals=np.diff(times);expected=spacing
        err=(intervals-expected)*1000;drift=100*(np.mean(intervals)/expected-1)
        print(f'{mode}: 8/8 markers; start={times[0]:.3f}s; median corr={qual:.3f}; min corr={min(scores):.3f}')
        print(f'  first-last {times[-1]-times[0]:.6f}s; expected {7*expected:.6f}s; mean interval error {np.mean(err):+.3f}ms; max absolute interval error {max(abs(err)):.3f}ms; relative duration error {drift:+.4f}%')
        print('  interval errors ms: '+', '.join(f'{e:+.3f}' for e in err))
        after=times[-1]+.5;found+=1
    print(f'Complete trains: {found}/{len(MODES)}. Missing or low-correlation trains need inspection; not proof of hardware failure.')
    print('These measurements do not resolve individual interrupt gaps or separate emulator, DAC and host mixer artifacts.')
    return 0 if found==len(MODES) else 2
if __name__=='__main__':
    if len(sys.argv)!=2:sys.exit('Usage: python3 analyze-capture.py capture.wav')
    sys.exit(main(Path(sys.argv[1])))
