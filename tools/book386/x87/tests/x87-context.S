/* Fiwix/Linux i386 fork/waitpid ABI. Check FPU state inheritance and
 * isolation across a child that changes its stack and control word. */
.text
.globl _start
_start:
 fninit
 fldcw cwparent
 fldl parent
 movl $2,%eax
 int $0x80
 testl %eax,%eax
 js forkfail
 jz child
 movl %eax,%ebx
 movl $7,%eax
 movl $status,%ecx
 xorl %edx,%edx
 int $0x80
 testl %eax,%eax
 js waitfail
 cmpl $0,status
 jne childfail
 fnstcw cwout
 movl $4,%ebx
 movw cwout,%ax
 andw $0x0f3f,%ax
 cmpw $0x073f,%ax
 jne exit
 fistpl out
 cmpl $37,out
 jne exit
 fninit
 xorl %ebx,%ebx
 jmp exit
child:
 movl $5,%ebx
 fnstcw cwout
 movw cwout,%ax
 andw $0x0f3f,%ax
 cmpw $0x073f,%ax
 jne exit
 fistpl out
 cmpl $37,out
 jne exit
 fninit
 fldl childval
 xorl %ebx,%ebx
 jmp exit
forkfail: movl $1,%ebx; jmp exit
waitfail: movl $2,%ebx; jmp exit
childfail: movl $3,%ebx
exit: movl $1,%eax
 int $0x80
.data
.align 4
parent: .double 37.0
childval: .double 99.0
cwparent: .word 0x077f
cwout: .word 0
out: .long 0
status: .long 0
.section .note.GNU-stack,"",@progbits
