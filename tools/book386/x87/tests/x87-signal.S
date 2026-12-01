/* Fiwix i386 syscall ABI. A handler clobbers x87 registers and CW; the
 * interrupted state must be restored. The handler has a fresh FPU state. */
.text
.globl _start
_start:
 fninit
 fldcw parentcw
 fldl parentval
 movl $48,%eax
 movl $10,%ebx
 movl $handler,%ecx
 int $0x80
 testl %eax,%eax
 js badsys
 movl $20,%eax
 int $0x80
 movl %eax,%ebx
 movl $37,%eax
 movl $10,%ecx
 int $0x80
 testl %eax,%eax
 js badsys
 movl $2,%ebx
 cmpl $1,ran
 jne exit
 fnstcw outcw
 movw outcw,%ax
 andw $0xf3f,%ax
 cmpw $0x73f,%ax
 jne exit
 fistpl result
 cmpl $37,result
 jne exit
 xorl %ebx,%ebx
 jmp exit
badsys: movl $1,%ebx
exit: fninit
 movl $1,%eax
 int $0x80
handler:
 fnstcw outcw
 movw outcw,%ax
 andw $0xf3f,%ax
 cmpw $0x33f,%ax
 jne badhandler
 fninit
 fld1
 fld1
 faddp %st,%st(1)
 fldcw handlercw
 movl $1,ran
 ret
badhandler: movl $3,ran;ret
.data
.align 4
parentval: .double 37
parentcw: .word 0x077f
handlercw: .word 0x0b7f
outcw: .word 0
result: .long 0
ran: .long 0
.section .note.GNU-stack,"",@progbits
