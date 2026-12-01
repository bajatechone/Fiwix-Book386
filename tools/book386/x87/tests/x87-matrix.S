/* Independent opcode/operand matrix. Every case returns a distinct index
 * on failure. All expected integer results are exact on native hardware. */
.text
.globl _start
.macro expect val
 fistpl out
 cmpl $\val,out
 jne exit
.endm
_start:
 fninit
 movl $1,%ebx
 filds i16
 fiadds i16
 expect 6
 incl %ebx
 fildl i32
 fisubl i32
 expect 0
 incl %ebx
 fildl i32
 fimull i32
 expect 49
 incl %ebx
 fildl i32
 fidivl i32
 expect 1
 incl %ebx
 filds i16
 fisubrs i16
 expect 0
 incl %ebx
 filds i16
 fidivrs i16
 expect 1
 incl %ebx
 fildll i64
 fistpll out64
 cmpl $0x23456789,out64
 jne exit
 cmpl $1,out64+4
 jne exit
 incl %ebx
 flds two32
 fadds three32
 expect 5
 incl %ebx
 fldl seven64
 fsubrl two64
 expect -5
 incl %ebx
 fldl two64
 fdivrl eight64
 expect 4
 incl %ebx
 fldl seven64
 fsts out32
 cmpl $0x40e00000,out32
 jne exit
 fstps out32
 cmpl $0x40e00000,out32
 jne exit
 incl %ebx
 filds i16
 fists out16
 cmpw $3,out16
 jne exit
 fistps out16
 cmpw $3,out16
 jne exit
 incl %ebx
 fbld packed
 fbstp packed_out
 cmpl $0x87654321,packed_out
 jne exit
 cmpl $0x00000009,packed_out+4
 jne exit
 cmpw $0x8000,packed_out+8
 jne exit
 incl %ebx
 fldt extone
 fstpt extout
 cmpl $0,extout
 jne exit
 cmpl $0x80000000,extout+4
 jne exit
 cmpw $0x3fff,extout+8
 jne exit
 incl %ebx
 fldz
 fxam
 fnstsw %ax
 andw $0x4700,%ax
 cmpw $0x4000,%ax
 jne exit
 fstp %st(0)
 incl %ebx
 fld1
 fchs
 fxam
 fnstsw %ax
 andw $0x4700,%ax
 cmpw $0x0600,%ax
 jne exit
 fabs
 expect 1
 incl %ebx
 fld1
 fldz
 fcom %st(1)
 fnstsw %ax
 andw $0x4500,%ax
 cmpw $0x0100,%ax
 jne exit
 fxch %st(1)
 fcomp %st(1)
 fnstsw %ax
 andw $0x4500,%ax
 jnz exit
 expect 0
 incl %ebx
 fld1
 fld1
 fcompp
 fnstsw %ax
 andw $0x4500,%ax
 cmpw $0x4000,%ax
 jne exit
 incl %ebx
 fld1
 fld1
 fucomp %st(1)
 fnstsw %ax
 andw $0x4500,%ax
 cmpw $0x4000,%ax
 jne exit
 expect 1
 incl %ebx
 fld1
 fld1
 fucompp
 fnstsw %ax
 andw $0x4500,%ax
 cmpw $0x4000,%ax
 jne exit
 incl %ebx
 fld1
 fst %st(1)
 fstp %st(0)
 expect 1
 incl %ebx
 fninit
 fld1
 fldl seven64
 fnstenv env
 fninit
 fld1
 fld1
 fldenv env
 fnstsw %ax
 andw $0x3800,%ax
 cmpw $0x3000,%ax
 jne exit
 fninit
 incl %ebx
 /* Non-absolute ModR/M/SIB using normal flat user segments. */
 movl $table,%esi
 movl $1,%edi
 fldl (%esi,%edi,8)
 faddl 0(%esi)
 expect 9
 incl %ebx
 /* Memory operands crossing a page boundary. */
 fldl crossval
 expect 5
 incl %ebx
 /* ROM constants: verify integral bounds, no implicit wait dependency. */
 fldl2t
 expect 3
 fldl2e
 expect 1
 fldlg2
 expect 0
 fldln2
 expect 1
 fninit
 xorl %ebx,%ebx
exit: movl $1,%eax
 int $0x80
.data
.align 8
i16: .word 3
out16: .word 0
i32: .long 7
i64: .quad 0x123456789
two32: .float 2.0
three32: .float 3.0
seven64: .double 7.0
two64: .double 2.0
eight64: .double 8.0
out: .long 0
out32: .long 0
out64: .quad 0
packed: .byte 0x21,0x43,0x65,0x87,0x09,0,0,0,0,0x80
packed_out: .space 10
extone: .quad 0x8000000000000000
 .word 0x3fff
extout: .space 10
env: .space 108
table: .double 2.0,7.0
.balign 4096
.space 4092
crossval: .double 5.0
.section .note.GNU-stack,"",@progbits
