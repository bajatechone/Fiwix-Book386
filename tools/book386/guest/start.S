.text
.globl _start
_start:
    pushl %esp
    call entry
    hlt
.section .note.GNU-stack,"",@progbits
