/*
 * fiwix/kernel/pic.c
 *
 * Copyright 2018-2021, Jordi Sanfeliu. All rights reserved.
 * Distributed under the terms of the Fiwix License.
 */

#include <fiwix/asm.h>
#include <fiwix/kernel.h>
#include <fiwix/config.h>
#include <fiwix/pic.h>
#include <fiwix/stdio.h>
#include <fiwix/string.h>

/* interrupt vector base addresses */
#define IRQ0_ADDR	0x20
#define IRQ8_ADDR	0x28

unsigned char pic_master_mask, pic_slave_mask;

void pic_write_mask(int pic, unsigned char mask)
{
	if(pic == PIC_MASTER) {
		pic_master_mask = mask;
	} else {
		pic_slave_mask = mask;
	}
	outport_b(pic + DATA, mask);
}

/*
 * This sends the command OCW3 to PIC (master or slave) to obtain the register
 * values. Slave is chained and represents IRQs 8-15. Master represents IRQs
 * 0-7, with IRQ 2 being the chain.
 */
static unsigned short int pic_get_irq_reg(int ocw3)
{
	outport_b(PIC_MASTER, ocw3);
	outport_b(PIC_SLAVE, ocw3);
	return (inport_b(PIC_SLAVE) << 8) | inport_b(PIC_MASTER);
}

static void change_irq_mask(int irq, int masked)
{
	unsigned int flags;
	unsigned char mask, bit;
	int pic;

	pic = (irq > 7) ? PIC_SLAVE : PIC_MASTER;
	bit = 1U << (irq & 7);
	SAVE_FLAGS(flags); CLI();
	mask = (pic == PIC_MASTER) ? pic_master_mask : pic_slave_mask;
	pic_write_mask(pic, masked ? mask | bit : mask & ~bit);
	RESTORE_FLAGS(flags);
}

void enable_irq(int irq)
{
	change_irq_mask(irq, 0);
}

void disable_irq(int irq)
{
	change_irq_mask(irq, 1);
}

void spurious_interrupt(int irq)
{
	int real;

	/* spurious interrupt treatment */
	real = pic_get_irq_reg(PIC_READ_ISR);
	if(!real) {
		/*
		 * If IRQ was not real and came from slave, then send
		 * an EOI to master because it doesn't know if the IRQ
		 * was a spurious interrupt from slave.
		 */
		if(irq > 7) {
			outport_b(PIC_MASTER, EOI);
		}
		if(kstat.sirqs < MAX_SPU_NOTICES) {
			printk("WARNING: spurious interrupt detected (unregistered IRQ %d).\n", irq);
		} else if(kstat.sirqs == MAX_SPU_NOTICES) {
			printk("WARNING: too many spurious interrupts; not logging any more.\n");
		}
		kstat.sirqs++;
		return;
	}
	ack_pic_irq(irq);
}

void ack_pic_irq(int irq)
{
	if(irq > 7) {
		outport_b(PIC_SLAVE, EOI);
	}
	outport_b(PIC_MASTER, EOI);
}

void pic_init(void)
{
	/* remap interrupts for PIC1 */
	outport_b(PIC_MASTER, ICW1_RESET);
	outport_b(PIC_MASTER + DATA, IRQ0_ADDR);	/* ICW2 */
	outport_b(PIC_MASTER + DATA, 1 << CASCADE_IRQ);	/* ICW3 */
	outport_b(PIC_MASTER + DATA, ICW4_8086EOI);

	/* remap interrupts for PIC2 */
	outport_b(PIC_SLAVE, ICW1_RESET);
	outport_b(PIC_SLAVE + DATA, IRQ8_ADDR);		/* ICW2 */
	outport_b(PIC_SLAVE + DATA, CASCADE_IRQ);	/* ICW3 */
	outport_b(PIC_SLAVE + DATA, ICW4_8086EOI);

	/* mask all IRQs except cascade */
	pic_write_mask(PIC_MASTER, (unsigned char)~(1U << CASCADE_IRQ));

	/* mask all IRQs */
	pic_write_mask(PIC_SLAVE, OCW1);
}
