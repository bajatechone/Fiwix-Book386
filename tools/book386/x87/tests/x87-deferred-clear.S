/* Direct x87 test: pending IE/ZE, no result/pop, FNCLEX, remasking,
 * FNSTENV/FNSAVE and FWAIT after clearing pending state. */
.text
.globl _start
_start:
 fninit
 movl $1,%ebx
 fldcw cz
 fld1
 fldz
 .byte 0xde,0xf9
 fnstsw %ax
 andw $0xb884,%ax
 cmpw $0xb084,%ax /* top remains 6, B+ES+ZE */
 jne exit
 fnclex
 fwait
 fnstsw %ax
 testw $0x8084,%ax
 jnz exit
 fistpl out
 cmpl $0,out
 jne exit
 fistpl out
 cmpl $1,out
 jne exit
 movl $2,%ebx
 fninit
 fldcw ci
 fld1
 fchs
 fsqrt
 fnstsw %ax
 andw $0xb881,%ax
 cmpw $0xb881,%ax /* top remains 7, B+ES+IE */
 jne exit
 fnclex
 fwait
 fistpl out
 cmpl $-1,out
 jne exit
 movl $3,%ebx
 fninit
 fld1
 fldz
 .byte 0xde,0xf9
 fldcw cz
 fnstsw %ax
 andw $0x8084,%ax
 cmpw $0x8084,%ax
 jne exit
 fnstenv env
 fwait /* FSTENV masks all exceptions */
 fnstcw cwout
 movw cwout,%ax
 andw $0x3f,%ax
 cmpw $0x3f,%ax
 jne exit
 fninit
 movl $4,%ebx
 fldcw cz
 fld1
 fldz
 .byte 0xde,0xf9
 fnsave env
 fwait /* FNSAVE resets the FPU */
 fnstsw %ax
 testw $0x8084,%ax
 jnz exit
 fninit
 xorl %ebx,%ebx
exit: movl $1,%eax
 int $0x80
.data
.align 4
cz: .word 0x037b
ci: .word 0x037e
cwout: .word 0
out: .long 0
env: .space 108
.section .note.GNU-stack,"",@progbits
