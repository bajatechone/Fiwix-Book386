/* Freestanding test of newly implemented finite x87 instructions. Exit code
 * identifies first failed case. Test native and in disposable Fiwix guest. */
.section .text
.globl _start
_start:
 fninit
 movl $1,%ebx
 fldl nine
 fsqrt
 fstpl out
 cmpl $0,out
 jne exit
 cmpl $0x40080000,out+4
 jne exit
 movl $2,%ebx
 fldl two
 fsqrt
 fstpl out
 cmpl $0x667f3bcd,out
 jne exit
 cmpl $0x3ff6a09e,out+4
 jne exit
 movl $3,%ebx
 fldl threehalf
 frndint
 fistpl out
 cmpl $4,out
 jne exit
 movl $4,%ebx
 fldl three
 fldl two
 fscale
 fstpl out
 fstp %st(0)
 cmpl $0,out
 jne exit
 cmpl $0x40300000,out+4
 jne exit
 movl $5,%ebx
 fldl twelve
 fxtract
 fstpl out
 cmpl $0,out
 jne exit
 cmpl $0x3ff80000,out+4
 jne exit
 fistpl out
 cmpl $3,out
 jne exit
 movl $6,%ebx
 fldl three
 fldl five
 fprem
 fnstsw %ax
 andw $0x4700,%ax
 cmpw $0x0200,%ax
 jne exit
 fistpl out
 fstp %st(0)
 cmpl $2,out
 jne exit
 movl $7,%ebx
 fldl three
 fldl five
 fprem1
 fnstsw %ax
 andw $0x4700,%ax
 cmpw $0x4000,%ax
 jne exit
 fistpl out
 fstp %st(0)
 cmpl $-1,out
 jne exit
 movl $8,%ebx
 fldl three
 fldl huge
1: fprem
 fnstsw %ax
 testw $0x0400,%ax
 jnz 1b
 fistpl out
 fstp %st(0)
 cmpl $1,out
 jne exit
 movl $9,%ebx
 fldpi
 fstpt extout
 cmpl $0x2168c235,extout
 jne exit
 cmpl $0xc90fdaa2,extout+4
 jne exit
 cmpw $0x4000,extout+8
 jne exit
 movl $10,%ebx
 fldz
 ftst
 fnstsw %ax
 andw $0x4500,%ax
 cmpw $0x4000,%ax
 jne exit
 ffree %st(0)
 fincstp
 fdecstp
 fld1
 fistpl out
 cmpl $1,out
 jne exit
 movl $11,%ebx
 fldl three
 fldl five
 fnsave env32
 frstor env32
 fistpl out
 cmpl $5,out
 jne exit
 fistpl out
 cmpl $3,out
 jne exit
 movl $12,%ebx
 fldl three
 fldl five
 .byte 0x66
 fnsave env16
 .byte 0x66
 frstor env16
 fistpl out
 cmpl $5,out
 jne exit
 fistpl out
 cmpl $3,out
 jne exit
 xorl %ebx,%ebx
exit: movl $1,%eax
 int $0x80
.section .data
.align 4
nine: .double 9.0
two: .double 2.0
threehalf: .double 3.5
three: .double 3.0
five: .double 5.0
twelve: .double 12.0
huge: .double 1267650600228229401496703205376.0 /* 2^100 mod 3 = 1 */
out: .quad 0
extout: .space 10
env32: .space 108
env16: .space 94
.section .note.GNU-stack,"",@progbits
