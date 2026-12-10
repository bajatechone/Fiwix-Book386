/* DOS high/upper-memory shim for the Book386 monitor's virtual RAM. */
.code16
.text
	.long 0xffffffff
	.word 0x8000
	.word strategy, request
	.ascii "BOOKXMS$"

strategy:
	movw	%bx, %cs:packet
	movw	%es, %cs:packet+2
	lret

request:
	pushw	%ax
	pushw	%bx
	pushw	%ds
	pushw	%es
	lesw	%cs:packet, %bx
	movw	$0x0100, %es:3(%bx)
	cmpb	$0, %es:2(%bx)
	jne	1f
	movw	$resident_end, %es:14(%bx)
	movw	%cs, %es:16(%bx)

	movw	$0xf000, %ax
	movw	%ax, %ds
	cmpw	$0x3342, 0x0700
	jne	missing_monitor
	cmpw	$0x3638, 0x0702
	jne	missing_monitor
	xorw	%ax, %ax
	movw	%ax, %ds
	pushf
	cli
	movw	0xbc, %ax
	movw	%ax, %cs:old_multiplex
	movw	0xbe, %ax
	movw	%ax, %cs:old_multiplex+2
	movw	$multiplex, 0xbc
	movw	%cs, 0xbe
	popf
	jmp	1f
missing_monitor:
	movw	$0x8103, %es:3(%bx)
1:
	popw	%es
	popw	%ds
	popw	%bx
	popw	%ax
	lret

multiplex:
	cmpw	$0x4300, %ax
	jne	2f
	movb	$0x80, %al
	iret
2:
	cmpw	$0x4310, %ax
	jne	3f
	pushw	%cs
	popw	%es
	movw	$xms, %bx
	iret
3:
	ljmp	*%cs:old_multiplex

xms:
	cmpb	$0, %ah
	jne	4f
	movw	$0x0300, %ax
	movw	$0x0100, %bx
	movw	$1, %dx
	lret
4:
	cmpb	$1, %ah
	jne	5f
	cmpb	$0, %cs:hma_owner
	jne	hma_busy
	movb	$1, %cs:hma_owner
	jmp	success
5:
	cmpb	$2, %ah
	jne	6f
	movb	$0, %cs:hma_owner
	jmp	success
6:
	cmpb	$7, %ah
	jbe	success		/* A20 enable, disable and query. */
	cmpb	$8, %ah
	jne	umb
	xorw	%ax, %ax	/* No extended-memory block allocator. */
	xorw	%dx, %dx
	movb	$0xa0, %bl
	lret
umb:
	cmpb	$0x10, %ah
	je	allocate_umb
	cmpb	$0x11, %ah
	jne	unsupported
	cmpw	$0xc000, %dx
	je	free_c
	cmpw	$0xe000, %dx
	jne	unsupported
	movb	$0, %cs:used_e
	jmp	success
free_c:
	movb	$0, %cs:used_c
	jmp	success
allocate_umb:
	cmpw	$0x1000, %dx
	ja	max_umb
	cmpb	$0, %cs:used_c
	jne	alloc_e
	movb	$1, %cs:used_c
	movw	$0xc000, %bx
	jmp	found_umb
alloc_e:
	cmpb	$0, %cs:used_e
	jne	no_umb
	movb	$1, %cs:used_e
	movw	$0xe000, %bx
found_umb:
	movw	$0x1000, %dx
	movw	$1, %ax
	lret
max_umb:
	cmpb	$0, %cs:used_c
	je	report_largest
	cmpb	$0, %cs:used_e
	jne	no_umb
report_largest:
	movw	$0x1000, %dx
	xorw	%ax, %ax
	movb	$0xb0, %bl
	lret
no_umb:
	xorw	%dx, %dx
	xorw	%ax, %ax
	movb	$0xb1, %bl
	lret
hma_busy:
	xorw	%ax, %ax
	movb	$0x91, %bl
	lret
unsupported:
	xorw	%ax, %ax
	movb	$0x80, %bl
	lret
success:
	movw	$1, %ax
	xorb	%bl, %bl
	lret

packet:
	.long 0
old_multiplex:
	.long 0
hma_owner:
	.byte 0
used_c:
	.byte 0
used_e:
	.byte 0
resident_end:
