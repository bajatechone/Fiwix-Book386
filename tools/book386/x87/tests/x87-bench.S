/* 10,000 iterations; exact expected result. Run 'time x87-bench'. */
.section .text
.globl _start
_start:
 fninit
 movl $10000,%ecx
 fldz
1: fld1
 fldl eight
 fmul %st(0),%st(1)
 fstp %st(0)
 fdivl four
 faddp %st,%st(1)
 decl %ecx
 jnz 1b
 fistpl out
 xorl %ebx,%ebx
 cmpl $20000,out
 je 2f
 incl %ebx
2: movl $1,%eax
 int $0x80
.section .data
.align 4
eight: .double 8.0
four: .double 4.0
out: .long 0
.section .note.GNU-stack,"",@progbits
