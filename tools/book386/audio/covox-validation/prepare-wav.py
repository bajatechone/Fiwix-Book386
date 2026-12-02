#!/usr/bin/env python3
"""Copy a user-provided PCM WAV into the private image as canonical RIFF and a short excerpt."""
import os, sys, wave
from pathlib import Path

def prepare(src, dest):
    dest=Path(dest)
    with wave.open(str(src), 'rb') as r:
        if (r.getnchannels(),r.getsampwidth(),r.getframerate(),r.getcomptype()) != (2,2,44100,'NONE'):
            raise ValueError('Expected 44,100 Hz, 16-bit, stereo uncompressed PCM WAV')
        n=r.getnframes()
        if not 0<n<=0x7ffffff0//4:
            raise ValueError('Empty or unsupported WAV length')
        short=min(n,30*44100)
        # Canonical PCM format 1 header, with no optional metadata chunks.
        with wave.open(str(dest/'goa44k.wav'),'wb') as full, wave.open(str(dest/'goa44k-test.wav'),'wb') as excerpt:
            for w in (full,excerpt):
                w.setnchannels(2);w.setsampwidth(2);w.setframerate(44100)
            pos=0
            while pos<n:
                want=min(16384,n-pos); data=r.readframes(want)
                if len(data)!=want*4: raise ValueError('Truncated WAV data')
                full.writeframesraw(data)
                if pos<short: excerpt.writeframesraw(data[:min(want,short-pos)*4])
                pos+=want
        (dest/'goa44k.frames').write_text(str(n)+'\n')
        (dest/'goa44k-test.frames').write_text(str(short)+'\n')
    print(f'Prepared {n} frames ({n/44100:.2f}s); excerpt {short} frames ({short/44100:.2f}s)')

if __name__=='__main__':
    if len(sys.argv)!=3: sys.exit('Usage: prepare-wav.py INPUT.wav OUTPUT_DIRECTORY')
    try: prepare(sys.argv[1],sys.argv[2])
    except (OSError,EOFError,wave.Error,ValueError) as e: sys.exit(f'WAV preparation failed: {e}')
