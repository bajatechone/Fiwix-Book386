#!/usr/bin/env python3
"""Compare only defined fields. A modern x87 run is not a 387 certificate."""
import argparse,json,struct,sys
from pathlib import Path
P=Path(__file__).resolve().parent

def w(b,i):return struct.unpack_from('<H',b,i)[0]
def capture(p,n):
 b=Path(p).read_bytes()
 if len(b)%220:raise ValueError(f'{p}: truncated record; {len(b)} bytes')
 d={}
 for i in range(0,len(b),220):
  r=b[i:i+220];k=struct.unpack_from('<I',r)[0]
  if k<1 or k>n or k in d:raise ValueError(f'{p}: unknown/duplicate ID {k}')
  d[k]=r[4:]
 return d

def state_diff(a,b,mask,width=28,regs=True,remainder=False):
 ix=(0,4,8) if width==28 else (0,2,4)
 ca,sa,ta=[w(a,i) for i in ix];cb,sb,tb=[w(b,i) for i in ix]
 if remainder and (sa|sb)&0x400:mask&=~0x4300
 errors=[]
 if (ca^cb)&0x1f3f:errors.append(f'CW {ca:04x}/{cb:04x}')
 if (sa^sb)&mask:errors.append(f'SW&{mask:04x} {sa&mask:04x}/{sb&mask:04x}')
 if ta!=tb:errors.append(f'TW {ta:04x}/{tb:04x}')
 if regs:
  for i in range(8):
   taga=(ta>>(2*((i+(sa>>11))&7)))&3;tagb=(tb>>(2*((i+(sb>>11))&7)))&3
   if taga==3 or tagb==3:continue
   x=a[width+i*10:width+(i+1)*10];y=b[width+i*10:width+(i+1)*10]
   if x!=y:errors.append(f'ST({i}) {x[::-1].hex()}/{y[::-1].hex()}')
 return errors

def compare(c,a,b):
 err=state_diff(a[:108],b[:108],c['status_mask'],remainder=c.get('remainder',False))
 n=c['payload_bytes'];kind=c['payload_kind'];x=a[108:108+n];y=b[108:108+n]
 if kind in ('env','save'):
  width=n-80 if kind=='save' else n
  err.extend('stored '+e for e in state_diff(x,y,0x38ff,width,kind=='save'))
 elif kind=='cw':
  if (w(x,0)^w(y,0))&0x1f3f:err.append('stored control word')
 elif kind=='sw':
  if (w(x,0)^w(y,0))&c['status_mask']:err.append('stored status word')
 elif x!=y:err.append('stored bytes '+x.hex()+'/'+y.hex())
 return err

def main():
 ap=argparse.ArgumentParser();ap.add_argument('reference');ap.add_argument('candidate');ap.add_argument('--reference-kind',choices=['modern-x87','physical-80387','other'],default='other');ap.add_argument('--json',type=Path);args=ap.parse_args()
 cs=json.loads((P/'manifest.json').read_text())['cases'];n=len(cs)
 try:a=capture(args.reference,n);b=capture(args.candidate,n)
 except (OSError,ValueError) as e:ap.error(str(e))
 rows=[];passed=0
 for c in cs:
  i=c['id']
  if i not in a or i not in b:status='MISSING';err=['reference' if i not in a else 'candidate'];
  else:
   err=compare(c,a[i],b[i]);status=('ROM-DIFF' if c['rom'] else 'MISMATCH') if err else 'PASS'
  if status=='PASS':passed+=1
  else:
   print(f'{status} {i:04d} {c["name"]}: {"; ".join(err)}')
   rows.append(dict(id=i,name=c['name'],status=status,details=err))
 print(f'{passed}/{n} exact defined-field matches; {sum(r["status"]=="MISMATCH" for r in rows)} mismatches; {sum(r["status"]=="ROM-DIFF" for r in rows)} ROM differences; {sum(r["status"]=="MISSING" for r in rows)} missing.')
 print('Reference type (operator supplied, not independently authenticated): '+args.reference_kind)
 print('Conformance verdict: '+('CORPUS PASS' if not rows else 'CORPUS NOT PASSED')+'; not a proof of exhaustive 80387 compatibility.')
 if args.json:args.json.write_text(json.dumps(dict(total=n,passed=passed,reference_kind=args.reference_kind,findings=rows),indent=2)+'\n')
 return int(bool(rows))
if __name__=='__main__':sys.exit(main())
