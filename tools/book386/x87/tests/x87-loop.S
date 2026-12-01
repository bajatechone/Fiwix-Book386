/* Generic x87/integer bridge: verify loop result, integer flags, both taken
 * and not-taken paths, and preservation of guest carry. */
.text
.globl _start
_start:
 fninit
 fldz
 movl $17,%ecx
 stc
loop:
 fld1
 faddp %st,%st(1)
 decl %ecx
 jnz loop
 pushfl
 popl %eax
 andl $0x8d5,%eax
 movl $1,%ebx
 cmpl $0x45,%eax
 jne exit
 fistpl out
 cmpl $17,out
 jne exit
 movl $2,%ebx
 fldz
 movl $0x7fffffff,%edx
 stc
 fld1
 faddp %st,%st(1)
 incl %edx
 jo taken
 jmp exit
taken:
 fld1
 faddp %st,%st(1)
 pushfl
 popl %eax
 andl $0x8d5,%eax
 cmpl $0x895,%eax
 jne exit
 cmpl $0x80000000,%edx
 jne exit
 fistpl out
 cmpl $2,out
 jne exit
 xorl %ebx,%ebx
exit: fninit
 movl $1,%eax
 int $0x80
.data
out: .long 0
.section .note.GNU-stack,"",@progbits
