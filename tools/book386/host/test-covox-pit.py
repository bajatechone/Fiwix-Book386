#!/usr/bin/env python3
"""Exercise extracted IRQ0 instructions with mocked port I/O, not physical IRQ entry."""
import pathlib, subprocess, tempfile, errno
root=pathlib.Path(__file__).resolve().parents[3]
asm=(root/'kernel/core386.S').read_text().split('.globl irq0; irq0:\n',1)[1].split('BUILD_IRQ(0, irq0_generic)',1)[0]
for a,b in {'outb %al, %dx':'movb %al, %ss:mock_dac; incl %ss:mock_writes','outb %al, $0x43':'movb %al, %ss:mock_mode; movl $0, %ss:mock_io_count','outb %al, $0x20':'incl %ss:mock_eoi','iret':'ret'}.items():
 assert a in asm,a
 asm=asm.replace(a,b)
# All four channel-0 bytes occur in known LSB/MSB order.
for b in ('movb %al, %ss:mock_low; incl %ss:mock_io_count','movb %al, %ss:mock_high; incl %ss:mock_io_count')*2:
 asm=asm.replace('outb %al, $0x40',b,1)
assert 'outb' not in asm
asm='#define ASM_FILE 1\n#include <fiwix/covox.h>\n.text\n.globl irq0\nirq0:\n'+asm+'''
irq0_generic:
 incl %ss:mock_ticks
 incl %ss:mock_eoi
 ret
.globl run_irq0
run_irq0:
 pushl %ds
 xorl %eax,%eax
 movw %ax,%ds
 movl $0x12345678,%eax
 movl $0x89abcdef,%edx
 movl $0xfedcba98,%ecx
 call irq0
 popl %ds
 cmpl $0x12345678,%eax
 jne 1f
 cmpl $0x89abcdef,%edx
 jne 1f
 cmpl $0xfedcba98,%ecx
 jne 1f
 xorl %eax,%eax
 ret
1: movl $1,%eax
 ret
.section .note.GNU-stack,"",@progbits
'''
c='''#include <fiwix/covox.h>
#define COVOX_COPY copy
static void copy(void*d,const void*s,unsigned n){unsigned char*a=d;const unsigned char*b=s;while(n--)*a++=*b++;}
#include "covox-core.inc"
struct covox_stream covox_pcm;
unsigned covox_pit_state,covox_pit_phase,covox_pit_divisor,covox_pit_irqs,kstat[5];
unsigned covox_pio_pit_active,covox_pit_deferred_entries;
unsigned mock_writes,mock_ticks,mock_eoi,mock_io_count;
unsigned char mock_dac,mock_mode,mock_low,mock_high;
extern int run_irq0(void);
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
static int run(void){unsigned r,i,d,t,w,base;unsigned rates[]={2048,4096,8192,11025,16000,22050,32000,44100};struct covox_stream *s=&covox_pcm;
 CHECK(!run_irq0()&&mock_ticks==1&&mock_eoi==1&&!mock_writes);
 for(r=0;r<sizeof(rates)/sizeof(rates[0]);r++){
  d=covox_pit_rate(rates[r]);CHECK(d&&d<COVOX_PIT_PERIOD);
  covox_clear(s);s->running=1;s->tail=COVOX_CAPACITY-1;s->head=s->tail+COVOX_CAPACITY;
  for(i=0;i<COVOX_CAPACITY;i++)s->ring[(i+COVOX_CAPACITY-1)&(COVOX_CAPACITY-1)]=(unsigned char)(i*37);
  covox_pit_phase=covox_pit_irqs=0;covox_pit_divisor=d;covox_pit_state=COVOX_PIT_ARM;
  t=mock_ticks;w=mock_writes;base=mock_eoi;
  CHECK(!run_irq0()&&mock_ticks==t+1&&mock_eoi==base+1&&mock_writes==w);
  CHECK(covox_pit_state==COVOX_PIT_PLAY&&mock_mode==0x34&&mock_io_count==2&&(mock_low|(mock_high<<8))==d);
  t=mock_ticks;
  for(i=0;i<COVOX_CAPACITY;i++){CHECK(!run_irq0());CHECK(mock_dac==(unsigned char)(i*37)&&covox_used(s)==COVOX_CAPACITY-i-1);}
  CHECK(mock_ticks-t==(COVOX_CAPACITY*d)/COVOX_PIT_PERIOD);
  CHECK(covox_pit_phase==(COVOX_CAPACITY*d)%COVOX_PIT_PERIOD&&s->tail==2*COVOX_CAPACITY-1);
  CHECK(!run_irq0()&&mock_dac==128&&s->underrun==1);
  s->eof=1;CHECK(!run_irq0()&&s->underrun==1);
  CHECK(covox_pit_irqs==COVOX_CAPACITY+2&&mock_eoi-base==COVOX_CAPACITY+3);
  covox_pit_state=COVOX_PIT_TAIL;w=mock_writes;t=mock_ticks;
  for(i=0;i<=COVOX_PIT_PERIOD/d+1&&covox_pit_state!=COVOX_PIT_IDLE;i++)CHECK(!run_irq0());
  CHECK(covox_pit_state==COVOX_PIT_IDLE&&mock_ticks==t+1&&mock_writes==w&&covox_pit_phase==0);
  CHECK(mock_io_count==2&&(mock_low|(mock_high<<8))==COVOX_PIT_PERIOD);
  CHECK(!run_irq0()&&mock_ticks==t+2&&mock_writes==w);
 }
 /* Multi-period nested debt must never invoke generic timer or double EOI. */
 covox_clear(s);s->running=1;s->head=4096;covox_pit_state=COVOX_PIT_PLAY;
 covox_pit_divisor=54;covox_pit_phase=COVOX_PIT_PERIOD-10;covox_pit_irqs=0;
 covox_pio_pit_active=1;covox_pit_deferred_entries=0;t=mock_ticks;base=mock_eoi;
 for(i=0;i<600;i++)CHECK(!run_irq0());
 CHECK(mock_ticks==t&&mock_eoi==base+600&&s->tail==600&&covox_pit_deferred_entries==600);
 CHECK(covox_pit_phase==COVOX_PIT_PERIOD-10+600*54);
 covox_pio_pit_active=0;
 for(i=0;i<3;i++)CHECK(!run_irq0());
 CHECK(mock_ticks==t+3&&mock_eoi==base+603&&s->tail==603);
 CHECK(covox_pit_phase==COVOX_PIT_PERIOD-10+603*54-3*COVOX_PIT_PERIOD);
 /* Closing with accumulated debt drains all due ticks before restore. */
 covox_pit_state=COVOX_PIT_TAIL;covox_pit_phase=3*COVOX_PIT_PERIOD+10;t=mock_ticks;w=mock_writes;base=mock_eoi;
 for(i=0;i<3;i++)CHECK(!run_irq0());
 CHECK(mock_ticks==t+3&&mock_eoi==base+3&&mock_writes==w&&covox_pit_state==COVOX_PIT_IDLE);
 return 0;
}
void entry(unsigned *sp){int r=run();__asm__ volatile("int $0x80"::"a"(1),"b"(r):"memory");for(;;){}}
'''
with tempfile.TemporaryDirectory() as td:
 p=pathlib.Path(td);(p/'irq.S').write_text(asm);(p/'test.c').write_text(c)
 inc=['-I'+str(root/'include'),'-I'+str(root/'drivers/char')]
 subprocess.run(['gcc','-m32','-march=i386','-O2','-ffreestanding','-fno-pie','-fno-stack-protector','-nostdlib','-no-pie','-static',*inc,str(root/'tools/book386/guest/start.S'),str(p/'irq.S'),str(p/'test.c'),'-o',str(p/'test')],check=True)
 try:
  subprocess.run([str(p/'test')],check=True)
  print('PASS: i386 PIT IRQ0 sample sequence, register preservation, logical tick division, nested debt/catch-up, arm/tail and EOI (mocked I/O)')
 except OSError as e:
  if e.errno!=errno.ENOEXEC: raise
  a=asm.replace('%ss:','').replace('pushl %eax','pushq %rax').replace('pushl %edx','pushq %rdx').replace('popl %eax','popq %rax').replace('popl %edx','popq %rdx').replace(' pushl %ds\n xorl %eax,%eax\n movw %ax,%ds\n','').replace(' popl %ds\n','')
  (p/'irq64.S').write_text(a);(p/'test64.c').write_text(c.split('void entry(',1)[0]+'int main(void){return run();}\n')
  subprocess.run(['gcc','-O2','-fno-pie','-no-pie',*inc,str(p/'irq64.S'),str(p/'test64.c'),'-o',str(p/'test64')],check=True)
  subprocess.run([str(p/'test64')],check=True)
  print('PASS: PIT IRQ0 sample sequence, logical tick division, arm/tail and EOI with x86-64 mocked I/O; i386 fixture compiled')
