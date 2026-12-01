/* Optional direct transcendental opcode test.  Compare with exact identities
 * and a 1e-12 bound for finite nontrivial values; not bit-exact ROM tests. */
.text
.globl _start
_start:
 fninit
 movl $1,%ebx
 fld1
 fsin
 fsubl sin1
 fabs
 fcompl eps
 fnstsw %ax
 andw $0x4500,%ax
 cmpw $0x0100,%ax
 jne exit
 movl $2,%ebx
 fld1
 fcos
 fsubl cos1
 fabs
 fcompl eps
 fnstsw %ax
 andw $0x4500,%ax
 cmpw $0x0100,%ax
 jne exit
 movl $3,%ebx
 fld1
 fldl eight
 fyl2x
 fistpl out
 cmpl $3,out
 jne exit
 movl $4,%ebx
 fld1
 f2xm1
 fistpl out
 cmpl $1,out
 jne exit
 movl $5,%ebx
 fldz
 fptan
 fistpl out
 cmpl $1,out
 jne exit
 fistpl out
 cmpl $0,out
 jne exit
 movl $6,%ebx
 fld1
 fld1
 fpatan
 fsubl quarterpi
 fabs
 fcompl eps
 fnstsw %ax
 andw $0x4500,%ax
 cmpw $0x0100,%ax
 jne exit
 movl $7,%ebx
 fld1
 fsincos
 fsubl cos1
 fabs
 fcompl eps
 fnstsw %ax
 andw $0x4500,%ax
 cmpw $0x0100,%ax
 jne exit
 fsubl sin1
 fabs
 fcompl eps
 fnstsw %ax
 andw $0x4500,%ax
 cmpw $0x0100,%ax
 jne exit
 movl $8,%ebx
 fld1
 fldl eighth
 fyl2xp1
 fsubl logval
 fabs
 fcompl eps
 fnstsw %ax
 andw $0x4500,%ax
 cmpw $0x0100,%ax
 jne exit
 movl $9,%ebx
 fldl limit
 fsin
 fnstsw %ax
 testw $0x400,%ax
 jz exit
 fstpl out64
 cmpl $0,out64
 jne exit
 cmpl $0x43e00000,out64+4
 jne exit
 fninit
 xorl %ebx,%ebx
exit: movl $1,%eax
 int $0x80
.data
.align 4
sin1: .double 0.8414709848078965
cos1: .double 0.5403023058681397
quarterpi: .double 0.7853981633974483
eps: .double 1e-12
eight: .double 8.0
out: .long 0
eighth: .double 0.125
logval: .double 0.16992500144231236
limit: .double 9223372036854775808.0
out64: .quad 0
.section .note.GNU-stack,"",@progbits
