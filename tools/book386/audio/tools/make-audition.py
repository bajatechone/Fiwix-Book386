#!/usr/bin/env python3
"""Generate an original GM bank audition (no third-party musical material)."""
import pathlib,struct,sys
p=pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else pathlib.Path(__file__).resolve().parents[1]/'guest/usr/share/midi'
p.mkdir(parents=True,exist_ok=True)
def vlq(n):
 b=[n&127];n>>=7
 while n:b.insert(0,(n&127)|128);n>>=7
 return bytes(b)
def make(name,drum=False):
 t=bytearray()
 def event(d,*b):t.extend(vlq(d)+bytes(b))
 event(0,0xff,0x51,3,7,161,32)
 if drum:
  for n in range(35,82):
   event(0,0x99,n,110);event(360,0x89,n,0);event(120,0xb9,120,0)
 else:
  for i in range(128):
   event(0,0xc0,i)
   for n in (60,67):event(0,0x90,n,100);event(720 if n==60 else 360,0x80,n,0);event(120,0xb0,120,0)
 event(0,0xff,0x2f,0)
 (p/name).write_bytes(b'MThd'+struct.pack('>IHHH',6,0,1,480)+b'MTrk'+struct.pack('>I',len(t))+t)
make('gm-audition.mid');make('gm-drums.mid',True)
