/* DOS character-device entry for the monitor's BIOS INT 67h EMS service. */
.code16
.text
	.long 0xffffffff
	.word 0x8000
	.word strategy, request
	.ascii "EMMXXXX0"

strategy:
	movw	%bx, %cs:packet
	movw	%es, %cs:packet+2
	lret

request:
	pushw	%ax
	pushw	%bx
	pushw	%es
	lesw	%cs:packet, %bx
	movw	$0x100, %es:3(%bx)	/* Done, ready. */
	cmpb	$0, %es:2(%bx)
	jne	1f
	movw	$0x4600, %ax
	int	$0x67
	cmpw	$0x0040, %ax
	je	2f
	movw	$0x8103, %es:3(%bx)	/* Missing EMS monitor. */
2:
	movw	$resident_end, %es:14(%bx)
	movw	%cs, %es:16(%bx)
1:
	popw	%es
	popw	%bx
	popw	%ax
	lret

packet:
	.long 0
resident_end:
