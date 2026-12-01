/* Gap probe: unmasked zero divide must remain pending until FWAIT.
 * A correct implementation should terminate via SIGFPE at FWAIT, not SIGILL
 * at FLDCW. Excluded from the ordinary all-pass suite until implemented. */
.text
.globl _start
_start:
 fninit
 fldcw cw
 fld1
 fldz
 .byte 0xde,0xf9
 fnstsw %ax
 andw $0x0084,%ax
 cmpw $0x0084,%ax
 jne no_pending
 movl $4,%eax
 movl $1,%ebx
 movl $msg,%ecx
 movl $msglen,%edx
 int $0x80
 fwait
 movl $2,%ebx
 jmp exit
no_pending: movl $1,%ebx
exit: movl $1,%eax
 int $0x80
.data
cw: .word 0x037b
msg: .ascii "Pending divide-by-zero status observed; executing FWAIT\n"
.set msglen, .-msg
.section .note.GNU-stack,"",@progbits
