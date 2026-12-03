import sys,wave,struct
from pathlib import Path
src,dst=map(Path,sys.argv[1:])
try:
    with wave.open(str(src),'rb') as r:
        if (r.getframerate(),r.getnchannels(),r.getsampwidth(),r.getcomptype())!=(44100,2,2,'NONE') or r.getnframes()<264600:
            print('Private WAV is not 44.1 kHz stereo PCM or too short; skipping optional excerpt');sys.exit(0)
        data=r.readframes(264600)
    if len(data)!=264600*4: raise ValueError('truncated input')
    with wave.open(str(dst),'wb') as w:
        w.setparams((2,2,44100,0,'NONE','not compressed'));w.writeframes(data)
    for rate in (8192,22050):
        out=bytearray(); fill=acc=0
        for l,r in struct.iter_unpack('<hh',data):
            v=(l+r+65536)//2; need=44100-fill
            if rate<need: acc+=v*rate; fill+=rate
            else: acc+=v*need; out.append(((acc+22050)//44100)>>8);fill=rate-need;acc=v*fill
        assert len(out)==rate*6
        (dst.parent/f'c7-music-{rate}.raw').write_bytes(out)
    print('Prepared private 6-second WAV and byte-exact raw references inside clone only')
except (OSError,ValueError,wave.Error,EOFError) as e:
    print(f'Optional music excerpt skipped: {e}');dst.unlink(missing_ok=True)
