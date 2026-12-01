/* Real x87 and guest differential smoke checks. No libc, i386 only. */
.text
.globl _start
_start:
 fninit
 movl $1,%ebx
 fld1
 fldz
 .byte 0xde,0xf9 /* FDIVP ST1, ST0 */
 fnstsw %ax
 testw $4,%ax
 jz exit
 fstpl out
 cmpl $0,out
 jne exit
 cmpl $0x7ff00000,out+4
 jne exit
 fninit
 movl $2,%ebx
 fld1
 fchs
 fsqrt
 fnstsw %ax
 testw $1,%ax
 jz exit
 fstpl out
 cmpl $0,out
 jne exit
 cmpl $0xfff80000,out+4
 jne exit
 fninit
 movl $3,%ebx
 fildl large
 fistps out
 fnstsw %ax
 testw $1,%ax
 jz exit
 cmpw $0x8000,out
 jne exit
 fninit
 movl $4,%ebx
 fstpt out
 fnstsw %ax
 andw $0x41,%ax
 cmpw $0x41,%ax
 jne exit
 cmpl $0xc0000000,out+4
 jne exit
 cmpw $0xffff,out+8
 jne exit
 fninit
 movl $5,%ebx
 movl $9,%ecx
1: fld1
 decl %ecx
 jnz 1b
 fnstsw %ax
 andw $0x241,%ax
 cmpw $0x241,%ax
 jne exit
 fninit
 movl $6,%ebx
 fldcw down
 fldpi
 fstpt out
 cmpl $0x2168c234,out
 jne exit
 cmpl $0xc90fdaa2,out+4
 jne exit
 cmpw $0x4000,out+8
 jne exit
 fninit
 movl $7,%ebx
 fldcw up
 fldpi
 fstpt out
 cmpl $0x2168c235,out
 jne exit
 fninit
 xorl %ebx,%ebx
exit:
 movl $1,%eax
 int $0x80
.data
.align 4
large: .long 40000
down: .word 0x077f
up: .word 0x0b7f
out: .space 10
.section .note.GNU-stack,"",@progbits
