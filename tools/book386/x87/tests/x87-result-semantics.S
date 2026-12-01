/* Native reference for deferred result semantics, not just signal delivery. */
.text
.globl _start
_start:
 fninit
 movl $1,%ebx
 fldcw cw_precision
 fld1
 faddl tiny
 fnstsw %ax
 andw $0x82a0,%ax
 cmpw $0x82a0,%ax
 jne exit
 fnclex
 fstpt result
 cmpl $1,result
 jne exit
 cmpl $0x80000000,result+4
 jne exit
 cmpw $0x3fff,result+8
 jne exit
 /* Unmasked memory overflow: no write, no pop, no new PE or C1. */
 fninit
 movl $2,%ebx
 fldcw cw_overflow
 fldl huge
 fstps dst
 fnstsw %ax
 andw $0xbab8,%ax
 cmpw $0xb888,%ax
 jne exit
 cmpl $0x12345678,dst
 jne exit
 fnclex
 fstpl result
 movl huge,%eax
 cmpl %eax,result
 jne exit
 movl huge+4,%eax
 cmpl %eax,result+4
 jne exit
 /* Unmasked memory underflow: same preservation. */
 fninit
 movl $3,%ebx
 fldcw cw_underflow
 fldl small
 fstps dst
 fnstsw %ax
 andw $0xbab8,%ax
 cmpw $0xb890,%ax
 jne exit
 cmpl $0x12345678,dst
 jne exit
 fnclex
 fstpl result
 movl small,%eax
 cmpl %eax,result
 jne exit
 movl small+4,%eax
 cmpl %eax,result+4
 jne exit
 /* Exact wrapped register result, with pop. */
 fninit
 movl $4,%ebx
 fldcw cw_overflow
 fldt large80
 fldt factor80
 fmulp %st,%st(1)
 fnstsw %ax
 andw $0xbab8,%ax
 cmpw $0xb888,%ax
 jne exit
 fnclex
 fstpt result
 cmpl $0,result
 jne exit
 cmpl $0x80000000,result+4
 jne exit
 cmpw $(0x3fff-7576),result+8
 jne exit
 fninit
 movl $5,%ebx
 fldcw cw_underflow
 fldt small80
 fldt divisor80
 fmulp %st,%st(1)
 fnstsw %ax
 andw $0xbab8,%ax
 cmpw $0xb890,%ax
 jne exit
 fnclex
 fstpt result
 cmpl $0,result
 jne exit
 cmpl $0x80000000,result+4
 jne exit
 cmpw $(0x3fff+7576),result+8
 jne exit
 fninit
 xorl %ebx,%ebx
exit: movl $1,%eax
 int $0x80
.data
.align 4
cw_precision: .word 0x0b5f
cw_overflow: .word 0x0377
cw_underflow: .word 0x036f
tiny: .double 8.47032947254300339068e-22
huge: .double 1e100
small: .double 1e-100
dst: .long 0x12345678
large80: .quad 0x8000000000000000
 .word 0x3fff+16000
factor80: .quad 0x8000000000000000
 .word 0x3fff+1000
small80: .quad 0x8000000000000000
 .word 0x3fff-16000
divisor80: .quad 0x8000000000000000
 .word 0x3fff-1000
result: .space 10
.section .note.GNU-stack,"",@progbits
