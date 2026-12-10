/* Optional minimal FreeDOS shell for RealDOOM's conventional memory layout. */
.code16
.text
.set com, 0x100

	cli
	movw	$0x3fe, %sp
	sti
	pushw	%cs
	popw	%ds
	pushw	%cs
	popw	%es
	movw	%cs, (com + args + 4)
	movw	%cs, (com + args + 8)
	movw	%cs, (com + args + 12)
	movw	$0x40, %bx
	movw	$0x4a00, %ax
	int	$0x21
	jc	failed

	movw	$0x0e00, %ax
	movw	$2, %dx
	int	$0x21
	pushw	%cs
	popw	%es
	movw	$0x4b00, %ax
	movw	$(com + program), %dx
	movw	$(com + args), %bx
	int	$0x21
	pushw	%cs
	popw	%ds
	jc	failed
	movw	$(com + returned), %dx
	jmp	print
failed:
	movw	$(com + failure), %dx
print:
	movb	$9, %ah
	int	$0x21
	xorw	%ax, %ax
	int	$0x16
	int	$0x19

program:
	.asciz "C:\\DOOM.EXE"
args:
	.word	0, 0x80, 0, 0x5c, 0, 0x6c, 0
returned:
	.ascii	"\r\nRealDOOM returned. Press a key to close DOS.\r\n$"
failure:
	.ascii	"\r\nCould not launch C:\\DOOM.EXE. Press a key to close DOS.\r\n$"
