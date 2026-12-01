#!/usr/bin/env python3
"""Provision/verify a DISPOSABLE, non-bootable 64 MiB swap transport partition.
Never opens block devices and never modifies existing images."""
import argparse, os, stat, struct
from pathlib import Path
PAGE=4096; START=2048; SECTORS=131072; DISK_SECTORS=134*16*63
MAGIC=b'FIWIX-SWAP-PAGING-V042-64M-9d86b8e1'
BLOCKS=(1,8192,16383)
def chs(lba):
 c,r=divmod(lba,16*63); h,s=divmod(r,63)
 return bytes((h,(s+1)|((c>>2)&0xc0),c&255))
def mbr():
 b=bytearray(512); b[446:462]=b'\0'+chs(START)+b'\x82'+chs(START+SECTORS-1)+struct.pack('<II',START,SECTORS); b[510:]=b'\x55\xaa'; return bytes(b)
def pattern(block):
 return struct.pack('<1024I',*((0x5a386040^(block*0x9e3779b9)^(word*0x01010101))&0xffffffff for word in range(1024)))
def create(path):
 with open(path,'xb') as f:
  f.truncate(DISK_SECTORS*512); f.seek(0); f.write(mbr()); f.seek(START*512);f.write(MAGIC.ljust(PAGE,b'\0')); f.flush();os.fsync(f.fileno())
 print(f'Created {path}; raw IDE disk, CHS 134/16/63, 64 MiB partition. experimental V042 paging disk.')
def verify(path):
 if not stat.S_ISREG(os.stat(path).st_mode):raise SystemExit('Regular image files only')
 with open(path,'rb') as f:
  if os.fstat(f.fileno()).st_size!=DISK_SECTORS*512 or f.read(512)!=mbr():raise SystemExit('Wrong scratch disk geometry/MBR')
  f.seek(START*512)
  if f.read(PAGE)!=MAGIC.ljust(PAGE,b'\0'):raise SystemExit('Wrong scratch marker')
  good=True
  for block in BLOCKS:
   f.seek(START*512+block*PAGE); got=f.read(PAGE); ok=got==pattern(block);good &= ok;print(f'Block {block}: '+('PASS (persisted)' if ok else 'NOT VERIFIED'))
 if not good:raise SystemExit(1)
 print('PASS: all three page patterns persisted on the scratch disk')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('action',choices=['create','verify']);p.add_argument('image',type=Path,nargs='?',default=Path.home()/'Downloads/Fiwix-SWAP-PAGING-V042.img');a=p.parse_args();(create if a.action=='create' else verify)(a.image)
