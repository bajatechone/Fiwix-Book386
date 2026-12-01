#!/usr/bin/env python3
"""Native differential tests for the integer runtime (not a guest kernel test)."""
import ctypes as C, pathlib, random, subprocess, tempfile
base=pathlib.Path(__file__).resolve().parents[4]
with tempfile.TemporaryDirectory() as td:
    so=pathlib.Path(td)/'runtime.so'; obj=pathlib.Path(td)/'runtime.o'
    subprocess.run(['gcc','-O2','-shared','-fPIC','-fno-stack-protector','-fcf-protection=none','-DCONFIG_MATH_EMULATION','-I',str(base/'include'),str(base/'kernel/runtime386.c'),'-o',str(so)],check=True)
    subprocess.run(['gcc','-m32','-march=i386','-std=c89','-O2','-ffreestanding','-fno-pie','-fno-stack-protector','-fcf-protection=none','-Wall','-Werror','-c','-DCONFIG_MATH_EMULATION','-I',str(base/'include'),str(base/'kernel/runtime386.c'),'-o',str(obj)],check=True)
    assert not subprocess.check_output(['nm','-u',str(obj)]).strip(), 'Unexpected 32-bit runtime dependency'
    lib=C.CDLL(str(so)); u=C.c_uint64; s=C.c_int64
    both=lib.__udivmoddi4;both.argtypes=[u,u,C.POINTER(u)];both.restype=u
    ud=lib.__udivdi3;ud.argtypes=[u,u];ud.restype=u
    um=lib.__umoddi3;um.argtypes=[u,u];um.restype=u
    sd=lib.__divdi3;sd.argtypes=[s,s];sd.restype=s
    sm=lib.__moddi3;sm.argtypes=[s,s];sm.restype=s
    rng=random.Random(386); mask=(1<<64)-1; checks=0
    vals=[0,1,2,3,(1<<31)-1,1<<31,(1<<32)-1,1<<32,(1<<32)+1,1<<63,mask]
    pairs=[(a,b) for a in vals for b in vals if b]
    for i in range(30000):
        a=rng.getrandbits(64); b=(rng.getrandbits(32) if i%3==0 else rng.getrandbits(64)) or 1
        pairs.append((a,b))
    for i in range(60000):
        # Wide coverage of normalized 64-bit divisors with n >= d.
        b=(rng.getrandbits(32+i%32)|(1<<32))
        a=rng.randrange(b,1<<64)
        pairs.append((a,b))
    for a,b in pairs:
        q,r=divmod(a,b); rr=u(); assert both(a,b,C.byref(rr))==q and rr.value==r; assert ud(a,b)==q;assert um(a,b)==r;checks+=4
        aa=C.c_int64(a).value;bb=C.c_int64(b).value
        if not bb or (aa==-(1<<63) and bb==-1):continue
        q=abs(aa)//abs(bb);q=-q if (aa<0)!=(bb<0) else q;r=aa-q*bb
        assert sd(aa,bb)==q;assert sm(aa,bb)==r;checks+=2
    print(f'{checks:,} native differential assertions passed; 32-bit object has no external dependencies.')
