/* Binary80 special operand regression. Exact native reference values. */
.text
.globl _start
.macro eq80 location, low, high, exponent
 cmpl $\low,\location
 jne exit
 cmpl $\high,\location+4
 jne exit
 cmpw $\exponent,\location+8
 jne exit
.endm
.macro flags value,mask
 fnstsw %ax
 andw $\mask,%ax
 cmpw $\value,%ax
 jne exit
.endm
_start:
 movl $1,%ebx
 fninit
 fldt negzero
 fxtract
 flags 4,0x3f
 fstpt out
 fstpt out2
 eq80 out,0,0,0x8000
 eq80 out2,0,0x80000000,0xffff
 incl %ebx
 fninit
 fldt neginf
 fxtract
 flags 0,0x3f
 fstpt out
 fstpt out2
 eq80 out,0,0x80000000,0xffff
 eq80 out2,0,0x80000000,0x7fff
 incl %ebx
 fninit
 fldt qnan
 fxtract
 flags 0,0x3f
 fstpt out
 fstpt out2
 eq80 out,0x123,0xc0000000,0x7fff
 eq80 out2,0x123,0xc0000000,0x7fff
 incl %ebx
 fninit
 fldt snan
 fxtract
 flags 1,0x3f
 fstpt out
 fstpt out2
 eq80 out,0x123,0xc0000000,0x7fff
 eq80 out2,0x123,0xc0000000,0x7fff
 incl %ebx
 fninit
 fldt tiny
 fxtract
 flags 2,0x3f
 fstpt out
 fstpt out2
 eq80 out,0,0x80000000,0x3fff
 eq80 out2,0,0x807a0000,0xc00d
 incl %ebx
 fninit
 fldt pseudo
 fxtract
 flags 2,0x3f
 fstpt out
 fstpt out2
 eq80 out,0,0x80000000,0x3fff
 eq80 out2,0,0xfff80000,0xc00c
 incl %ebx
 fninit
 fld1
 fldt unsupported
 fucompp
 flags 0x4501,0x453f
 incl %ebx
 fninit
 fldz
 fldt negzero
 fucompp
 flags 0x4000,0x453f
 incl %ebx
 fninit
 fld1
 fldt pseudo
 fucompp
 flags 0x0102,0x453f
 incl %ebx
 fninit
 fldt neginf
 fbstp out
 flags 1,0x3f
 eq80 out,0,0xc0000000,0xffff
 incl %ebx
 fninit
 fld1
 fldt tiny
 fscale
 flags 2,0x3f
 fstpt out
 eq80 out,2,0,0
 incl %ebx
 fninit
 fld1
 fldt neginf
 fscale
 flags 0,0x3f
 fstpt out
 eq80 out,0,0x80000000,0xffff
 incl %ebx
 fninit
 fld1
 fldt neginf
 fprem
 flags 1,0x3f
 fstpt out
 eq80 out,0,0xc0000000,0xffff
 incl %ebx
 fninit
 fldt posinf
 fldt negzero
 fprem1
 flags 0,0x473f
 fstpt out
 eq80 out,0,0,0x8000
 incl %ebx
 fninit
 fld1
 fldt qnan
 fprem
 flags 0,0x3f
 fstpt out
 eq80 out,0x123,0xc0000000,0x7fff
 incl %ebx
 fninit
 fildll minint
 fistpll out
 cmpl $0,out
 jne exit
 cmpl $0x80000000,out+4
 jne exit
 flags 0,0x3f
 incl %ebx
 fninit
 fldt negzero
 fstpl out
 cmpl $0,out
 jne exit
 cmpl $0x80000000,out+4
 jne exit
 flags 0,0x3f
 xorl %ebx,%ebx
exit:
 fninit
 movl $1,%eax
 int $0x80
.data
negzero: .quad 0; .word 0x8000
posinf: .quad 0x8000000000000000; .word 0x7fff
neginf: .quad 0x8000000000000000; .word 0xffff
qnan: .quad 0xc000000000000123; .word 0x7fff
snan: .quad 0x8000000000000123; .word 0x7fff
tiny: .quad 1; .word 0
pseudo: .quad 0x8000000000000000; .word 0
unsupported: .quad 1; .word 0x4000
minint: .quad 0x8000000000000000
out: .space 10
out2: .space 10
.section .note.GNU-stack,"",@progbits
