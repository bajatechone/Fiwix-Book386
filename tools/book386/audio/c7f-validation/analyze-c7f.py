#!/usr/bin/env python3
"""External timing from host audio samples; not a per-IRQ jitter trace."""
import sys, wave
from pathlib import Path
import numpy as np
from scipy import signal
from importlib.util import spec_from_file_location,module_from_spec
spec=spec_from_file_location('fixtures',Path(__file__).with_name('make-c7f-fixtures.py'));f=module_from_spec(spec);spec.loader.exec_module(f)

def load(path):
    with wave.open(str(path),'rb') as w:
        if w.getsampwidth()!=2 or w.getcomptype()!='NONE': raise ValueError('Need PCM16 WAV')
        sr=w.getframerate(); ch=w.getnchannels(); x=np.frombuffer(w.readframes(w.getnframes()),dtype='<i2').astype(np.float32).reshape(-1,ch).mean(axis=1)
    if sr!=48000:raise ValueError('Capture at 48000 Hz using capture-host.sh')
    return signal.resample_poly(x,1,4),12000

def train(x,sr,name,rate,f0,f1,after):
    actual=1193182/(146 if rate==8192 else 54) if name.startswith('pit') else rate
    expected=f.INTERVAL*rate/actual;start=max(0,round(after*sr));x=x[start:];best=None
    # Several stretch templates tolerate moderate clock drift; score remains a proxy.
    for stretch in (1.,1.05,1.10,1.15,.97):
        nominal=f.samples(rate,f0,f1); t=np.arange(round(len(nominal)*sr/actual*stretch))*actual/sr/stretch
        tpl=np.interp(t,np.arange(len(nominal)),nominal).astype(np.float32);tpl-=tpl.mean();n=len(tpl)
        if len(x)<n:continue
        corr=signal.correlate(x,tpl,mode='valid',method='fft');cs=np.r_[0,np.cumsum(x,dtype=np.float64)];ss=np.r_[0,np.cumsum(x.astype(np.float64)**2)];energy=np.maximum(0,ss[n:]-ss[:-n]-(cs[n:]-cs[:-n])**2/n)
        score=np.abs(corr)/np.sqrt(np.maximum(energy,1.)*float(np.dot(tpl,tpl)));score[energy<n*25]=0;score=np.minimum(score,1.)
        peaks,_=signal.find_peaks(score,height=.35,distance=round(sr*.9));
        if score[0]>=.35:peaks=np.r_[0,peaks]
        for p in peaks:
            seq=[int(p)]
            for _ in range(11):
                cand=peaks[(peaks>seq[-1]+.72*sr*expected)&(peaks<seq[-1]+1.35*sr*expected)]
                if not len(cand):break
                seq.append(int(cand[np.argmax(score[cand])]))
            if len(seq)!=12:continue
            intervals=np.diff(seq)/sr;quality=float(np.median(score[seq]))-.15*float(np.std(intervals)/expected)
            if best is None or quality>best[0]:best=(quality,(np.array(seq)+start)/sr,score[seq],expected)
    return best

def main(path):
    x,sr=load(path);print(f'C7F independent capture: {path.name}, {len(x)/sr:.3f} s at host sample time; analysis rate {sr} Hz');after=0;found=0
    for name,rate,f0,f1 in f.MODES:
        result=train(x,sr,name,rate,f0,f1,after)
        if result is None:print(f'{name}: NOT MEASURED (no complete marker train)');continue
        _,times,scores,expected=result;intervals=np.diff(times);err=(intervals-expected)*1000
        drift=100*(float(np.mean(intervals))/expected-1);effective=rate*f.INTERVAL/float(np.mean(intervals))
        print(f'{name}: 12/12 markers, start={times[0]:.4f}s, median correlation={np.median(scores):.3f}, min={min(scores):.3f}')
        print(f'  expected interval={expected:.6f}s; mean interval={np.mean(intervals):.6f}s; duration error={drift:+.3f}%; estimated output rate={effective:.2f} Hz; max absolute interval error={max(abs(err)):.3f}ms')
        print('  interval errors ms: '+', '.join(f'{v:+.2f}' for v in err));after=times[-1]+.5;found+=1
    print(f'Complete marker trains: {found}/5. Incomplete trains are inconclusive. Host mixer/emulator effects and actual hardware remain separate unknowns.')
    return 0 if found==5 else 2
if __name__=='__main__':sys.exit(main(Path(sys.argv[1])))
