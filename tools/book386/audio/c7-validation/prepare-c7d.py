#!/usr/bin/env python3
import pathlib, sys, subprocess, wave, zlib, shutil
p=pathlib.Path(sys.argv[1]); wav=p/'goa44k.wav'; raw=p/'c7d-full-8192.raw'; manifest=p/'c7d-manifest'
if not wav.is_file():
    raise SystemExit('goa44k.wav missing; import it into the input image first')
with wave.open(str(wav),'rb') as f:
    assert (f.getframerate(),f.getnchannels(),f.getsampwidth(),f.getcomptype())==(44100,2,2,'NONE'), 'Expected 44.1k stereo PCM16 WAV'
    frames=f.getnframes()
    if not 1 <= frames <= 44100*840: raise SystemExit('Unexpected WAV length')
if not shutil.which('ffmpeg'): raise SystemExit('Install ffmpeg on Pop!_OS first')
subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-i',str(wav),'-ac','1','-ar','8192','-f','u8',str(raw)],check=True)
def meta(f):
    n=0;c=0
    with f.open('rb') as fd:
        for b in iter(lambda:fd.read(1048576),b''): n+=len(b);c=zlib.crc32(b,c)
    return n,c
n,c=meta(wav);rn,rc=meta(raw)
if abs(rn-frames*8192//44100)>2: raise SystemExit('Unexpected preconverted PCM length')
manifest.write_text(f'{n} {c} {frames} {rn} {rc}\n')
print('Prepared private WAV and PCM checksums locally:', n, rn)
