/* Same corpus, three wrappers. 16-bit DOS uses real-mode 32-bit FNSAVE
 * format; 32-bit ELF is the target; 64-bit wrapper is only a build smoke test. */
.section .text
.globl _start
.if DOS
.code16
.elseif NATIVE64
.code64
.else
.code32
.endif
_start:
 cld
.if DOS
 pushw %cs
 popw %ds
 pushw %cs
 popw %es
 /* Create new file only. DOS 3.0+; do not overwrite a previous reference. */
 movw $0x5b00,%ax
 xorw %cx,%cx
 movw $filename,%dx
 int $0x21
 jc fail
 movw %ax,handle
.endif
 /* Optional start/end IDs for restarting after a failed guest case. */
.if !DOS && !NATIVE64
 cmpl $1,(%esp)
 jbe args_done
 cmpl $3,(%esp)
 ja fail
 movl 8(%esp),%esi
 call parse_id
 movw %ax,first_case
 movw %ax,last_case
 cmpl $3,(%esp)
 jne args_done
 movl 12(%esp),%esi
 call parse_id
 cmpw first_case,%ax
 jb fail
 movw %ax,last_case
args_done:
.endif
 /* Verify a coprocessor responds; DOS must be booted with an installed FPU. */
 fninit
 fnstcw probe
 fwait
 movw probe,%ax
 andw $0x1f3f,%ax
 cmpw $0x033f,%ax
 jne fail
.include "cases.inc"
 fninit
.if DOS
 movw handle,%bx
 movw $0x3e00,%ax
 int $0x21
 jc fail
 movw $0x4c00,%ax
 int $0x21
.elseif NATIVE64
 xorl %edi,%edi
 movl $60,%eax
 syscall
.else
 xorl %ebx,%ebx
 movl $1,%eax
 int $0x80
.endif
.if !DOS && !NATIVE64
parse_id:
 xorl %eax,%eax
parse_loop:
 movzbl (%esi),%edx
 testl %edx,%edx
 jz parse_done
 subl $48,%edx
 cmpl $9,%edx
 ja fail
 imull $10,%eax
 addl %edx,%eax
 cmpl $CASE_COUNT,%eax
 ja fail
 incl %esi
 jmp parse_loop
parse_done:
 testl %eax,%eax
 jz fail
 ret
.endif
clear_payload:
.if DOS
 movw $payload,%di
 movw $108,%cx
.else
 movl $payload,%edi
 movl $108,%ecx
.endif
 xorb %al,%al
 rep stosb
 ret
emit:
 /* One 220-byte record: ID, 108-byte save, 108-byte scratch. */
 fnsavel record+4
 fwait
.if DOS
 movw handle,%bx
 movw $0x4000,%ax
 movw $record,%dx
 movw $220,%cx
 int $0x21
 jc fail
 cmpw $220,%ax
 jne fail
.elseif NATIVE64
 movl $1,%eax
 movl $1,%edi
 movl $record,%esi
 movl $220,%edx
 syscall
 cmpq $220,%rax
 jne fail
.else
 movl $4,%eax
 movl $1,%ebx
 movl $record,%ecx
 movl $220,%edx
 int $0x80
 cmpl $220,%eax
 jne fail
.endif
 ret
fail:
.if DOS
 movw $0x4c01,%ax
 int $0x21
.elseif NATIVE64
 movl $1,%edi
 movl $60,%eax
 syscall
.else
 movl $1,%ebx
 movl $1,%eax
 int $0x80
.endif
/* COM has a single segment; ELF uses writable .data. */
.if !DOS
.section .data
.endif
.balign 4
first_case: .word 1
last_case: .word CASE_COUNT
record: .long 0
.space 108
payload: .space 108
probe: .word 0xffff
handle: .word 0
filename: .asciz "X87REF.BIN"
.balign 4
single: .float 1.375
double: .double 1.375
double_a: .double -2.625
two: .double 2.0
three: .double 3.0
half: .double 0.5
neg_half: .double -0.5
neg: .double -2.5
int16: .word -7
int32: .long 12345
int64: .quad -123456789123456789
bcd: .byte 0x89,0x67,0x45,0x23,0x01,0,0,0,0,0x80
zero80: .quad 0; .word 0
negzero80: .quad 0; .word 0x8000
tiny80: .quad 1; .word 0
pden80: .quad 0x8000000000000000; .word 0
unnormal80: .quad 0x4000000000000000; .word 0x3fff
inf80: .quad 0x8000000000000000; .word 0x7fff
ninf80: .quad 0x8000000000000000; .word 0xffff
qnan80: .quad 0xc000000000000123; .word 0x7fff
snan80: .quad 0x8000000000000123; .word 0x7fff
normal80: .quad 0xabcdef123456789a; .word 0x3fff
large80: .quad 0x87654321abcdef00; .word 0x403d
range80: .quad 0x8000000000000000; .word 0x403e
.macro cw value
cw_\value: .word 0x\value+0x3f
.endm
cw 000
cw 200
cw 300
cw 400
cw 600
cw 700
cw 800
cw a00
cw b00
cw c00
cw e00
cw f00
.section .note.GNU-stack,"",@progbits
