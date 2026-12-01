#!/usr/bin/env python3
"""Generate one deterministic instruction corpus for 387 DOS and flat i386 ELF.
No CPUID, 486+ x87 instructions, external runtime, or unmasked DOS exceptions."""
import json
from pathlib import Path
p=Path(__file__).resolve().parent
cases=[]; asm=[]
BASE=0x38ff # TOP, ES, SF, exception flags; do not compare B/reserved bits
ROUND=BASE|0x200
CMP=BASE|0x4700
TRIG=ROUND|0x400
FULL=BASE|0x4700

def add(name,pre,op,mask=ROUND,payload=0,kind='bytes',rom=False,extra=None):
    i=len(cases)+1
    cases.append(dict(id=i,name=name,status_mask=mask,payload_bytes=payload,payload_kind=kind,rom=rom,**(extra or {})))
    asm.extend(['.if !DOS', f' cmpw ${i}, first_case',f' ja skip_{i}', f' cmpw ${i}, last_case', f' jb skip_{i}', '.endif', ' fninit',' call clear_payload',f' movw ${i}, record',f'body_{i}:',*[' '+x for x in pre],*[' '+x for x in op],f'end_{i}:', ' call emit',f'skip_{i}:'])

def raw(a,b):return f'.byte 0x{a:02x},0x{b:02x}'
# All real and integer memory arithmetic groups, all precision/rounding modes.
for pc in (0,0x200,0x300):
 for rc in (0,0x400,0x800,0xc00):
  cw=f'cw_{pc+rc:03x}'
  for opcode,operand in [(0xd8,'single'),(0xdc,'double'),(0xda,'int32'),(0xde,'int16')]:
   for k in range(8):
    # assembler emits correct memory address width for each platform
    op=['add','mul','com','comp','sub','subr','div','divr'][k]
    mnemonic=('fi'+op+('s' if opcode==0xde else 'l')) if opcode in (0xda,0xde) else ('f'+op+('s' if opcode==0xd8 else 'l'))
    add(f'{mnemonic} {operand} PC={pc>>8} RC={rc>>10}',[f'fldcw {cw}','fldl double_a'],[f'{mnemonic} {operand}'],CMP if k in (2,3) else ROUND)
# Every documented register index in the D8/DC/DE arithmetic encodings.
stack=['fldl two','fldl three','fldl half','fldl neg','fldz','fld1','fldl double_a','fldl double']
for opcode,groups in [(0xd8,range(8)),(0xdc,(0,1,4,5,6,7)),(0xde,(0,1,4,5,6,7))]:
 for k in groups:
  for i in range(8):
   add(f'{opcode:02X} {0xc0+8*k+i:02X} register arithmetic',stack,[raw(opcode,0xc0+8*k+i)],CMP if k in (2,3) else ROUND)
for i in range(8):
 for opcode,k,label in [(0xd9,0,'FLD'),(0xd9,1,'FXCH'),(0xdd,0,'FFREE'),(0xdd,2,'FST'),(0xdd,3,'FSTP'),(0xdd,4,'FUCOM'),(0xdd,5,'FUCOMP')]:
  add(f'{label} ST({i})',stack,[raw(opcode,0xc0+8*k+i)],CMP if k in (4,5) else (BASE if label=='FFREE' else ROUND))
  if label=='FLD' and i<7:add(f'FLD ST({i}) room',stack[1:],[raw(opcode,0xc0+i)])
for a,b,name in [(0xde,0xd9,'FCOMPP'),(0xda,0xe9,'FUCOMPP'),(0xd9,0xd0,'FNOP'),(0xd9,0xe0,'FCHS'),(0xd9,0xe1,'FABS'),(0xd9,0xe4,'FTST'),(0xd9,0xf6,'FDECSTP'),(0xd9,0xf7,'FINCSTP')]:
 add(name,['fld1','fldl neg'],[raw(a,b)],CMP if name in ('FCOMPP','FUCOMPP','FTST') else ROUND)
# FXAM every important binary80 class, including empty and unsupported.
for v in ('zero80','negzero80','tiny80','pden80','unnormal80','inf80','ninf80','qnan80','snan80','normal80','empty'):
 add('FXAM '+v,[] if v=='empty' else [f'fldt {v}'],['fxam'],FULL)
# Constant loads under four rounding modes (ROM behavior may differ).
for rc in (0,0x400,0x800,0xc00):
 for m,name in enumerate(('FLD1','FLDL2T','FLDL2E','FLDPI','FLDLG2','FLDLN2','FLDZ')):
  add(f'{name} RC={rc>>10}',[f'fldcw cw_{0x300+rc:03x}'],[raw(0xd9,0xe8+m)],ROUND,rom=m not in (0,6))
# Unary/transcendental paths and hard inputs. Range-out cases must preserve stack.
for name,ops in [('FSQRT',('zero80','negzero80','normal80','neg','tiny80','inf80','qnan80')),('FRNDINT',('zero80','negzero80','double','neg','half','tiny80','inf80','qnan80')),('FXTRACT',('zero80','negzero80','normal80','tiny80','inf80','qnan80')),('F2XM1',('zero80','negzero80','half','neg_half','qnan80','ninf80')),('FSIN',('zero80','negzero80','half','normal80','large80','range80','inf80','qnan80')),('FCOS',('zero80','negzero80','half','normal80','large80','range80','inf80','qnan80')),('FPTAN',('zero80','negzero80','half','normal80','large80','range80','inf80','qnan80')),('FSINCOS',('zero80','negzero80','half','normal80','large80','range80','inf80','qnan80'))]:
 for v in ops:
  load='fldt' if v.endswith('80') else 'fldl'
  rom=name in ('F2XM1','FSIN','FCOS','FPTAN','FSINCOS') and v in ('half','neg_half','normal80','large80')
  add(name+' '+v,[f'{load} {v}'],[name.lower()],TRIG if name in ('FSIN','FCOS','FPTAN','FSINCOS') else ROUND,rom=rom)
for name in ('FPATAN','FYL2X','FYL2XP1','FSCALE','FPREM','FPREM1'):
 for v in ('half','two','neg_half','zero80','inf80','qnan80','large80'):
  load='fldt' if v.endswith('80') else 'fldl'
  add(name+' '+v,['fldl three',f'{load} {v}'],[name.lower()],FULL if name.startswith('FPREM') else ROUND,rom=name in ('FPATAN','FYL2X','FYL2XP1') and v not in ('zero80','inf80','qnan80'),extra={'remainder':True} if name.startswith('FPREM') else None)
# All documented operand-size memory transfers and conversions.
for pc in (0,0x200,0x300):
 for rc in (0,0x400,0x800,0xc00):
  for op,size in [('fsts',4),('fstps',4),('fstl',8),('fstpl',8),('fstpt',10),('fists',2),('fistps',2),('fistl',4),('fistpl',4),('fistpq',8),('fbstp',10)]:
   add(f'{op} PC={pc>>8} RC={rc>>10}',[f'fldcw cw_{pc+rc:03x}','fldt normal80'],[f'{op} payload'],ROUND,size)
for op,v in [('flds','single'),('fldl','double'),('fldt','normal80'),('filds','int16'),('fildl','int32'),('fildq','int64'),('fbld','bcd')]:
 add(op+' memory',[],[f'{op} {v}'])
for op,size in [('fistps',2),('fistpl',4),('fistpq',8),('fbstp',10),('fstps',4),('fstpl',8)]:
 for v in ('inf80','qnan80','tiny80','large80'):
  add(op+' '+v,[f'fldt {v}'],[f'{op} payload'],ROUND,size)
# Control/environment/save forms: compare defined fields and all live registers.
for width,sz in [('s',14),('l',28)]:
 add('FNSTENV '+width,['fldcw cw_b00','fld1','fldz'],[f'fnstenv{width} payload'],BASE,sz,'env')
 add('FLDENV '+width,['fldcw cw_b00','fld1','fldz'],[f'fnstenv{width} payload','fld1',f'fldenv{width} payload'],BASE,sz,'env')
 add('FNSAVE '+width,['fldcw cw_b00','fld1','fldz'],[f'fnsave{width} payload'],BASE,sz+80,'save')
 add('FRSTOR '+width,['fldcw cw_b00','fld1','fldz'],[f'fnsave{width} payload','fldl neg',f'frstor{width} payload'],BASE,sz+80,'save')
add('FNSTCW/FLDCW',['fldcw cw_b00'],['fnstcw payload'],BASE,2,'cw')
add('FNSTSW memory',['fld1','fldz'],['fnstsw payload'],BASE,2,'sw')
add('FNSTSW AX',['fld1','fldz'],['fnstsw %ax','movw %ax,payload'],BASE,2,'sw')
add('FNCLEX',['fldz','fldz','fdivp %st,%st(1)'],['fnclex'],BASE)
add('FNINIT',['fldcw cw_b00','fld1','fldz'],['fninit'],BASE)
add('FWAIT',['fld1'],['fwait'],BASE)
add('stack underflow',[],['fadd %st(1),%st'],ROUND)
add('stack overflow',stack,['fld1'],ROUND)
# Legacy documented encodings are isolated from the main corpus: no undefined opcodes.
# Address-size and segment-override forms are covered separately by x87-matrix.
(p/'cases.inc').write_text('\n'.join(asm)+'\n')
(p/'manifest.json').write_text(json.dumps({'format':'X87C1','record_bytes':220,'cases':cases},indent=2)+'\n')
print(len(cases),'cases generated')
