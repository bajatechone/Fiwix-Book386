/* Compare binary80 results and defined sticky flags against a native x87 oracle.
 * Exit 1: value mismatch; 2: exception status mismatch. Case index printed
 * in hexadecimal using the raw Fiwix/Linux i386 write syscall. */
.text
.globl _start
_start:
 movl $ref_cases,%esi
 xorl %edi,%edi
loop:
 fninit
 fldcw (%esi)
 fldt 6(%esi)
 fldt 16(%esi)
 movzwl 2(%esi),%eax
 testl %eax,%eax
 jz addop
 cmpl $1,%eax
 je mulop
 cmpl $2,%eax
 je subop
 .byte 0xde,0xf9
 jmp result
addop: .byte 0xde,0xc1
 jmp result
mulop: .byte 0xde,0xc9
 jmp result
subop: .byte 0xde,0xe9
result:
 fnstsw %ax
 andl $0x23f,%eax
 cmpw 4(%esi),%ax
 jne badflag
 fstpt out
 movl out,%eax
 cmpl 26(%esi),%eax
 jne badval
 movl out+4,%eax
 cmpl 30(%esi),%eax
 jne badval
 movw out+8,%ax
 cmpw 34(%esi),%ax
 jne badval
 addl $36,%esi
 incl %edi
 cmpl $ref_count,%edi
 jb loop
 xorl %ebx,%ebx
 jmp exit
badflag: movl $2,%ebp
 jmp report
badval: movl $1,%ebp
report:
 movl %edi,%eax
 movl $message+13,%ecx
 movl $8,%edx
hex:
 movl %eax,%ebx
 andl $15,%ebx
 movb digits(%ebx),%bl
 movb %bl,(%ecx)
 decl %ecx
 shrl $4,%eax
 decl %edx
 jnz hex
 movl $4,%eax
 movl $1,%ebx
 movl $message,%ecx
 movl $15,%edx
 int $0x80
 movl %ebp,%ebx
exit:
 fninit
 movl $1,%eax
 int $0x80
.data
out: .space 10
message: .ascii "case: 00000000\n"
.section .rodata
digits: .ascii "0123456789abcdef"
.include "oracle-data.inc"
.section .note.GNU-stack,"",@progbits
