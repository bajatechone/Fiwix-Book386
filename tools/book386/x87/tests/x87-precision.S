/* Check binary80 output exactly, including precision-control and rounding. */
.text
.globl _start
_start:
 fninit
 movl $1,%ebx
 fldl three
 fmull five
 fstpt out
 cmpl $0,out
 jne exit
 cmpl $0xf0000000,out+4
 jne exit
 cmpw $0x4002,out+8
 jne exit
 movl $2,%ebx
 fldl five
 fsubl three
 fstpt out
 cmpl $0,out
 jne exit
 cmpl $0x80000000,out+4
 jne exit
 cmpw $0x4000,out+8
 jne exit
 movl $3,%ebx
 fldl three
 fsubl five
 fstpt out
 cmpl $0,out
 jne exit
 cmpl $0x80000000,out+4
 jne exit
 cmpw $0xc000,out+8
 jne exit
 /* 1+2^-24: halfway at 24-bit PC; ties-to-even returns 1. */
 movl $4,%ebx
 fldcw pc24
 fld1
 faddl tiny24
 fstpt out
 cmpl $0,out
 jne exit
 cmpl $0x80000000,out+4
 jne exit
 cmpw $0x3fff,out+8
 jne exit
 movl $5,%ebx
 fldcw pc24up
 fld1
 faddl tiny24
 fstpt out
 cmpl $0,out
 jne exit
 cmpl $0x80000100,out+4
 jne exit
 cmpw $0x3fff,out+8
 jne exit
 /* 1+2^-53: halfway at 53-bit PC; ties-to-even returns 1. */
 movl $6,%ebx
 fldcw pc53
 fld1
 faddl tiny53
 fstpt out
 cmpl $0,out
 jne exit
 cmpl $0x80000000,out+4
 jne exit
 cmpw $0x3fff,out+8
 jne exit
 movl $7,%ebx
 fldcw pc53up
 fld1
 faddl tiny53
 fstpt out
 cmpl $0x800,out
 jne exit
 cmpl $0x80000000,out+4
 jne exit
 cmpw $0x3fff,out+8
 jne exit
 /* Same inputs at extended precision: exact. */
 movl $8,%ebx
 fldcw pc64
 fld1
 faddl tiny53
 fstpt out
 cmpl $0x400,out
 jne exit
 cmpl $0x80000000,out+4
 jne exit
 cmpw $0x3fff,out+8
 jne exit
 /* Signed zero from a direct binary64 load. */
 movl $9,%ebx
 fldl negzero
 fstpt out
 cmpl $0,out
 jne exit
 cmpl $0,out+4
 jne exit
 cmpw $0x8000,out+8
 jne exit
 fninit
 xorl %ebx,%ebx
exit: movl $1,%eax
 int $0x80
.data
.align 4
three: .double 3.0
five: .double 5.0
tiny24: .quad 0x3e70000000000000
tiny53: .quad 0x3ca0000000000000
negzero: .quad 0x8000000000000000
pc24: .word 0x007f
pc24up: .word 0x087f
pc53: .word 0x027f
pc53up: .word 0x0a7f
pc64: .word 0x037f
out: .space 10
.section .note.GNU-stack,"",@progbits
