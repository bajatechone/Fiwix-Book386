/* Freestanding i386 Linux/Fiwix ABI test; exit 0 success, 1 failure. */
.section .text
.globl _start
_start:
    fninit
    fldz
    fld1
    faddp %st,%st(1)
    fildll big
    fdivl divisor
    faddp %st,%st(1)
    fistpll out
    cmpl $2147483649,out
    jne fail
    cmpl $0,out+4
    jne fail
    fldl three
    fldl two
    .byte 0xde,0xe9  # FSUBP ST(1),ST(0)
    fstpl out
    cmpl $0,out
    jne fail
    cmpl $0x3ff00000,out+4
    jne fail
    fld1
    fld1
    fucompp
    fnstsw %ax
    andl $0x4500,%eax
    cmpl $0x4000,%eax
    jne fail
    fnstcw oldcw
    movw $0x077f,newcw
    fldcw newcw
    fldl fraction
    fistpl out
    cmpl $1,out
    jne fail
    fldcw oldcw
    fldl fraction
    fistpl out
    cmpl $2,out
    jne fail
    xorl %ebx,%ebx
    jmp exit
fail: movl $1,%ebx
exit: movl $1,%eax
    int $0x80
.section .data
.align 4
big: .quad 4294967296
divisor: .double 2.0
three: .double 3.0
two: .double 2.0
fraction: .double 1.75
out: .quad 0
oldcw: .word 0
newcw: .word 0
.section .note.GNU-stack,"",@progbits
