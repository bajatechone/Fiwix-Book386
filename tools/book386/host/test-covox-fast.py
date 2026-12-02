#!/usr/bin/env python3
"""Run the actual IRQ8 queue instructions in a 32-bit host process.
Only privileged port I/O and IRET are replaced with memory fixtures/RET.
This checks machine instructions, not hardware interrupt entry/timing.
"""
import errno, pathlib, subprocess, tempfile
root=pathlib.Path(__file__).resolve().parents[3]
source=(root/'kernel/core386.S').read_text()
asm=source.split('.globl irq8; irq8:\n',1)[1].split('BUILD_IRQ(8, irq8_generic)',1)[0]
asm=asm.replace('inb $0x40, %al', 'movb %ss:mock_pit_low, %al', 1).replace('inb $0x40, %al', 'movb %ss:mock_pit_high, %al', 1)
replacements={
 'outb %al, $0x43':'movb %al, %ss:mock_pit_latch',
 'outb %al, $0x70':'movb %al, %ss:mock_index',
 'inb $0x71, %al':'movb %ss:mock_status, %al',
 'outb %al, %dx':'movb %al, %ss:mock_dac; incl %ss:mock_writes',
 'outb %al, $0xa0':'movb %al, %ss:mock_slave',
 'outb %al, $0x20':'movb %al, %ss:mock_master',
 '\tiret':'\tret',
}
for a,b in replacements.items():
 assert asm.count(a)==1,a
 asm=asm.replace(a,b)
asm='#define ASM_FILE 1\n#include <fiwix/covox.h>\n.text\n.globl irq8\nirq8:\n'+asm+'''\nirq8_generic:
 incl %ss:mock_generic
 ret
.globl run_irq8
run_irq8:
 pushl %ebx
 pushl %ds
 xorl %eax,%eax
 movw %ax,%ds
 movl $0x12345678,%eax
 movl $0x89abcdef,%edx
 movl $0xfedcba98,%ecx
 call irq8
 popl %ds
 cmpl $0x12345678,%eax
 jne 1f
 cmpl $0x89abcdef,%edx
 jne 1f
 cmpl $0xfedcba98,%ecx
 jne 1f
 xorl %eax,%eax
 jmp 2f
1: movl $1,%eax
2: popl %ebx
 ret
.section .note.GNU-stack,"",@progbits
'''
c='''#include <fiwix/covox.h>
#define COVOX_COPY copy
static void copy(void*d,const void*s,unsigned n){unsigned char*a=d;const unsigned char*b=s;while(n--)*a++=*b++;}
#include "covox-core.inc"
struct covox_stream covox_pcm;
unsigned covox_fast_active, kstat[5],covox_interrupt;
unsigned mock_writes,mock_generic;
unsigned covox_trace,covox_prev_count,covox_gap_count,covox_min_gap,covox_max_gap,covox_late_gaps,covox_short_gaps,covox_late_limit,covox_short_limit;
unsigned char mock_pit_low,mock_pit_high,mock_pit_latch;
static void pit(unsigned v){mock_pit_low=v;mock_pit_high=v>>8;}
unsigned char mock_index,mock_status,mock_dac,mock_slave,mock_master;
extern int run_irq8(void);
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
static int run(void){unsigned i;struct covox_stream *s=&covox_pcm;
 CHECK(!run_irq8()&&mock_generic==1&&!mock_writes);
 covox_fast_active=1;s->running=1;mock_status=0x10;
 CHECK(!run_irq8()&&mock_index==12&&mock_slave==32&&mock_master==32&&!mock_writes);
 mock_status=0x40;s->tail=COVOX_CAPACITY-1;s->head=s->tail+COVOX_CAPACITY;
 for(i=0;i<COVOX_CAPACITY;i++)s->ring[(i+COVOX_CAPACITY-1)&(COVOX_CAPACITY-1)]=(unsigned char)(i*37);
 for(i=0;i<COVOX_CAPACITY;i++){CHECK(!run_irq8());CHECK(mock_dac==(unsigned char)(i*37));CHECK(covox_used(s)==COVOX_CAPACITY-i-1);}
 CHECK(s->tail==2*COVOX_CAPACITY-1);
 CHECK(!run_irq8()&&mock_dac==128&&s->underrun==1);
 s->eof=1;CHECK(!run_irq8()&&s->underrun==1);
 s->eof=0;s->underrun=0x7fffffff;CHECK(!run_irq8()&&s->underrun==0x7fffffff);
 s->head=0x7fffffff;s->tail=s->head-1;CHECK(!run_irq8()&&s->tail==0x7fffffff);
 CHECK(kstat[4]==covox_interrupt&&covox_interrupt==mock_writes+1);
 CHECK(!covox_gap_count);
 covox_trace=1;covox_prev_count=~0U;covox_min_gap=COVOX_PIT_PERIOD;covox_late_limit=218;covox_short_limit=72;
 pit(100);CHECK(!run_irq8());pit(11885);CHECK(!run_irq8());pit(11585);CHECK(!run_irq8());pit(11565);CHECK(!run_irq8());
 CHECK(covox_gap_count==3&&covox_min_gap==20&&covox_max_gap==300&&covox_late_gaps==1&&covox_short_gaps==1&&!mock_pit_latch);
 covox_trace=0;CHECK(!run_irq8()&&covox_gap_count==3);
 return 0;}
void entry(unsigned *sp){int r=run();__asm__ volatile("int $0x80"::"a"(1),"b"(r):"memory");for(;;){}}
'''
with tempfile.TemporaryDirectory() as td:
 p=pathlib.Path(td);(p/'irq.S').write_text(asm);(p/'test.c').write_text(c)
 subprocess.run(['gcc','-m32','-march=i386','-O2','-ffreestanding','-fno-pie','-fno-stack-protector','-nostdlib','-no-pie','-static','-I'+str(root/'include'),'-I'+str(root/'drivers/char'),str(root/'tools/book386/guest/start.S'),str(p/'irq.S'),str(p/'test.c'),'-o',str(p/'test')],check=True)
 try:
  subprocess.run([str(p/'test')],check=True)
  print('PASS: native i386 fast IRQ8 queue instructions, null DS, register preservation, wrap, saturation, nonperiodic IRQ and fallback (mocked I/O)')
 except OSError as e:
  if e.errno!=errno.ENOEXEC: raise
  # Some x86-64 sandboxes disable execution of ELF32. Exercise the same
  # 32-bit data/branch instructions with a 64-bit call/return wrapper.
  # This cannot validate legacy segment semantics or interrupt entry.
  a=asm.replace('%ss:','').replace('pushl %eax','pushq %rax').replace('pushl %edx','pushq %rdx').replace('popl %eax','popq %rax').replace('popl %edx','popq %rdx').replace('pushl %ebx','pushq %rbx').replace('popl %ebx','popq %rbx').replace(' pushl %ds\n xorl %eax,%eax\n movw %ax,%ds\n','').replace(' popl %ds\n','')
  (p/'irq64.S').write_text(a)
  (p/'test64.c').write_text(c.split('void entry(',1)[0]+'int main(void){return run();}\n')
  subprocess.run(['gcc','-O2','-fno-pie','-no-pie','-I'+str(root/'include'),'-I'+str(root/'drivers/char'),str(p/'irq64.S'),str(p/'test64.c'),'-o',str(p/'test64')],check=True)
  subprocess.run([str(p/'test64')],check=True)
  print('PASS: fast IRQ8 queue instructions with x86-64 wrapper and mocked I/O; i386 fixture compiled, native ELF32 execution unavailable')
