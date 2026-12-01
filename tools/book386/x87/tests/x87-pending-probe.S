/* Build with --defsym CASE=0..4. Tests pending IE/DE/PE/OE/UE plus FWAIT.
 * Exit status 136 AND marker are required. Native x87 reference separately. */
.text
.globl _start
_start:
 fninit
 fldcw cw
 .if CASE==0
 fld1
 fchs
 fsqrt
 .elseif CASE==1
 flds denorm
 .elseif CASE==2
 fld1
 faddl tiny
 .elseif CASE==3
 fldl huge
 fsts dst
 .elseif CASE==4
 fldl small
 fsts dst
 .endif
 fnstsw %ax
 andw $mask,%ax
 cmpw $mask,%ax
 jne failed
 movl $4,%eax
 movl $1,%ebx
 movl $msg,%ecx
 movl $len,%edx
 int $0x80
 fwait
 movl $2,%ebx
 jmp exit
failed: movl $1,%ebx
exit: movl $1,%eax
 int $0x80
.data
.if CASE==0
 cw: .word 0x037e
 .set mask,0x0081
.elseif CASE==1
 cw: .word 0x037d
 .set mask,0x0082
.elseif CASE==2
 cw: .word 0x035f
 .set mask,0x00a0
.elseif CASE==3
 cw: .word 0x0377
 .set mask,0x0088
.elseif CASE==4
 cw: .word 0x036f
 .set mask,0x0090
.endif
denorm: .long 1
tiny: .double 8.47032947254300339068e-22 /* 2^-70 */
huge: .double 1.0e100
small: .double 1.0e-100
dst: .long 0
msg: .ascii "Pending exception status observed; executing FWAIT\n"
.set len,.-msg
.section .note.GNU-stack,"",@progbits
