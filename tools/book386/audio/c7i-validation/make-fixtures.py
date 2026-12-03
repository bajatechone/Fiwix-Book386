#!/usr/bin/env python3
"""C7I matched synthetic source WAV and exact unsigned-8-bit box-resampled PCM."""
import math, struct, sys, wave, hashlib, shutil, zlib
from pathlib import Path
SR=44100
SECONDS=16
PERIOD=2
MARKERS=8
PULSE=.5
RATES=(8192,22050)
MODES={'rtc-window': (8192, False), 'rtc-expanded': (8192, False), 'pit-window': (8192, True), 'pit-expanded': (8192, True), 'pit22-window': (22050, True), 'pit22-expanded': (22050, True), 'pit-cached': (8192, True), 'pit22-cached': (22050, True), 'pit22-raw-cached': (22050, True)}

def reference(rate, frames):
    out=bytearray(); fill=total=0
    for sample in frames:
        s=sample+32768; need=SR-fill
        if rate<need: total+=s*rate; fill+=rate
        else:
            total+=s*need;out.append(((total+SR//2)//SR)>>8)
            fill=rate-need;total=s*fill
    assert len(out)==SECONDS*rate
    return bytes(out)

def main(p):
    p.mkdir(parents=True,exist_ok=True)
    # Broad low-frequency two-tone marker with stable envelope; no chirp
    # template required for timing. Exactly identical source in every mode.
    n=round(SR*PULSE); ramp=round(SR*.025)
    pulse=[round(22000*min(1,i/ramp,(n-1-i)/ramp)*(.65*math.sin(2*math.pi*440*i/SR)+.35*math.sin(2*math.pi*970*i/SR))) for i in range(n)]
    frames=(pulse+[0]*(SR*PERIOD-n))*MARKERS
    with wave.open(str(p/'c7g-reference.wav'),'wb') as w:
        w.setparams((2,2,SR,0,'NONE','not compressed'))
        w.writeframes(b''.join(struct.pack('<hh',v,v) for v in frames))
    # Separate inodes prevent the preceding live test from warming the exact
    # same file. Bytes remain identical; cache state is not fully controlled.
    for mode in tuple(m for m in MODES if not m.endswith("raw-cached")):
        shutil.copyfile(p/"c7g-reference.wav",p/f"c7g-{mode}.wav")
    data=(p/'c7g-reference.wav').read_bytes()
    (p/'c7i-crc-manifest').write_text(f'{len(data)} {zlib.crc32(data)}\n')
    for rate in RATES:
        data=reference(rate,frames);(p/f'c7g-{rate}.raw').write_bytes(data)
        print(f'{rate}: {len(data)} samples sha256={hashlib.sha256(data).hexdigest()}')
if __name__=='__main__':main(Path(sys.argv[1]))
