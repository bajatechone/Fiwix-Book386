/* Direct special-value transcendental opcode tests, native-reference cases. */
.text
.globl _start
.macro same location,lo,hi,ex
 cmpl $\lo,\location
 jne exit
 cmpl $\hi,\location+4
 jne exit
 cmpw $\ex,\location+8
 jne exit
.endm
.macro status value
 fnstsw %ax
 andw $0x3c3f,%ax
 cmpw $\value,%ax
 jne exit
.endm
_start:
 movl $1,%ebx
 fninit
 fldt negzero
 fsin
 status 0x3800
 fstpt out
 same out,0,0,0x8000
 incl %ebx
 fninit
 fldt negzero
 fsincos
 status 0x3000
 fstpt out
 fstpt out2
 same out,0,0x80000000,0x3fff
 same out2,0,0,0x8000
 incl %ebx
 fninit
 fldt posinf
 fsin
 status 0x3801
 fstpt out
 same out,0,0xc0000000,0xffff
 incl %ebx
 fninit
 fldt neginf
 f2xm1
 status 0x3800
 fstpt out
 same out,0,0x80000000,0xbfff
 incl %ebx
 fninit
 fldt qnan
 fptan
 status 0x3000
 fstpt out
 fstpt out2
 same out,0x123,0xc0000000,0x7fff
 same out2,0x123,0xc0000000,0x7fff
 incl %ebx
 fninit
 fldt snan
 fsincos
 status 0x3001
 fstpt out
 fstpt out2
 same out,0x123,0xc0000000,0x7fff
 same out2,0x123,0xc0000000,0x7fff
 xorl %ebx,%ebx
exit: fninit
 movl $1,%eax
 int $0x80
.data
negzero: .quad 0; .word 0x8000
posinf: .quad 0x8000000000000000; .word 0x7fff
neginf: .quad 0x8000000000000000; .word 0xffff
qnan: .quad 0xc000000000000123; .word 0x7fff
snan: .quad 0x8000000000000123; .word 0x7fff
out: .space 10
out2: .space 10
.section .note.GNU-stack,"",@progbits
