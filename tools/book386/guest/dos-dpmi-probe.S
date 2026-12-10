/* FreeDOS .COM probe: install on the test floppy and run DPMICHK. */
.code16
.text
.set com, 0x100
	movw	%ds, (com + regs + 36)
	movw	$0x1687, %ax
	int	$0x2f
	testw	%ax, %ax
	jne	real_fail
	movw	%di, (com + entry_ptr)
	movw	%es, (com + entry_ptr + 2)
	xorw	%ax, %ax
	lcall	*(com + entry_ptr)
	jc	real_fail
	pushw	%ds
	popw	%es

	movw	$0x0400, %ax
	int	$0x31
	jc	protected_fail
	cmpw	$0x005a, %ax
	jne	protected_fail
	xorw	%ax, %ax
	movw	$1, %cx
	int	$0x31
	jc	protected_fail
	movw	%ax, %bx
	movw	$1, %ax
	int	$0x31
	jc	protected_fail

	movw	$0x0501, %ax
	xorw	%bx, %bx
	movw	$0x1000, %cx
	int	$0x31
	jc	protected_fail
	movw	$0x0502, %ax
	int	$0x31
	jc	protected_fail
	movw	$0x0300, %ax
	movw	$0x12, %bx
	xorw	%cx, %cx
	movw	$(com + regs), %di
	int	$0x31
	jc	protected_fail
	cmpw	$640, (com + regs + 28)
	jne	protected_fail

	movw	$(com + success), %dx
	jmp	protected_print
protected_fail:
	movw	$(com + failure), %dx
protected_print:
	movw	%dx, (com + regs + 20)
	movw	$0x0900, (com + regs + 28)
	movw	$0x0300, %ax
	movw	$0x21, %bx
	xorw	%cx, %cx
	movw	$(com + regs), %di
	int	$0x31
	jmp	quit
real_fail:
	movw	$(com + failure), %dx
	movb	$9, %ah
	int	$0x21
quit:
	movw	$0x4c00, %ax
	int	$0x21
entry_ptr:
	.long	0
regs:
	.space	50
success:
	.ascii	"DPMI descriptor, memory and BIOS calls passed\r\n$"
failure:
	.ascii	"DPMI test failed\r\n$"
