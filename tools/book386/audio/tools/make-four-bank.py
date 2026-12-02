#!/usr/bin/env python3
"""Generate original experimental 4-op variants from the A3 bank; no external data."""
import re,pathlib
root=pathlib.Path(__file__).resolve().parents[1]
s=(root/'src/gm_bank.h').read_text().split('static const Patch patch[GM_PROGRAMS]={',1)[1].split('};',1)[0]
rows=re.findall(r'\{([^}]+)\},\s*/\*\s*(\d+):\s*(.*?)\s*\*/',s)
assert len(rows)==128
# alg, mod multiplier, carrier multiplier, modulation attenuation, carrier attenuation, wave
recipes=[(1,3,2,35,22,0),(1,7,2,38,24,0),(3,2,4,17,24,0),(1,3,2,33,25,0),
 (0,1,1,36,5,0),(1,2,1,39,24,0),(1,3,2,39,26,0),(0,1,1,33,7,0),
 (2,2,1,34,8,0),(1,2,2,39,28,0),(1,3,2,33,22,1),(1,2,1,37,24,0),
 (2,3,1,37,10,1),(1,4,2,35,23,0),(1,5,2,34,24,0),(2,3,1,38,12,2)]
def fmt(a):return '{'+','.join(f'0x{x:02x}' for x in a)+'}'
out=['/* Original experimental four-operator extensions of the A3 bank. */','typedef struct { Patch a,b; u8 alg; } FourPatch;','static const FourPatch fourbank[GM_PROGRAMS]={']
for v,num,name in rows:
 i=int(num);a=[int(x,16) for x in v.split(',')];alg,m,c,ml,cl,w=recipes[i//8]
 b=a.copy();b[0]=(a[0]&0xf0)|m;b[1]=(a[1]&0xf0)|c;b[2]=ml+(i%3);b[3]=cl+(i%3);b[8]=w;b[9]=0;b[10]=0
 # balance summed carriers, or keep upstream operators audible as modulators.
 if alg==1:a[3]=(a[3]&0xc0)|min(63,(a[3]&63)+8)
 if alg==3:a[2]=18+(i%4)*2;a[3]=30;b[2]=22;b[3]=27
 if alg==0:a[3]=24+(i%4)*2
 if alg==2:a[2]=20+(i%4)*2;a[3]=30
 out.append(f' {{{fmt(a)},{fmt(b)},{alg}}}, /* {i}: {name} */')
out.append('};\n');(root/'src/gm_four.h').write_text('\n'.join(out))
