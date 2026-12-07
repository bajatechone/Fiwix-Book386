/*
 * fiwix/drivers/block/ata.c
 *
 * Copyright 2018-2022, Jordi Sanfeliu. All rights reserved.
 * Distributed under the terms of the Fiwix License.
 */

#include <fiwix/asm.h>
#include <fiwix/kernel.h>
#include <fiwix/covox.h>
#include <fiwix/ata.h>
#include <fiwix/ata_pci.h>
#include <fiwix/ata_hd.h>
#include <fiwix/atapi_cd.h>
#include <fiwix/devices.h>
#include <fiwix/sleep.h>
#include <fiwix/sched.h>
#include <fiwix/cpu.h>
#include <fiwix/pic.h>
#include <fiwix/irq.h>
#include <fiwix/pci.h>
#include <fiwix/fs.h>
#include <fiwix/blk_queue.h>
#include <fiwix/mm.h>
#include <fiwix/errno.h>
#include <fiwix/stdio.h>
#include <fiwix/string.h>

static struct fs_operations ata_driver_ops = {
	0,
	0,

	ata_open,
	ata_close,
	NULL,			/* read */
	NULL,			/* write */
	ata_ioctl,
	ata_llseek,
	NULL,			/* readdir */
	NULL,			/* readdir64 */
	NULL,			/* mmap */
	NULL,			/* select */

	NULL,			/* readlink */
	NULL,			/* followlink */
	NULL,			/* bmap */
	NULL,			/* lockup */
	NULL,			/* rmdir */
	NULL,			/* link */
	NULL,			/* unlink */
	NULL,			/* symlink */
	NULL,			/* mkdir */
	NULL,			/* mknod */
	NULL,			/* truncate */
	NULL,			/* create */
	NULL,			/* rename */

	ata_read,
	ata_write,

	NULL,			/* read_inode */
	NULL,			/* write_inode */
	NULL,			/* ialloc */
	NULL,			/* ifree */
	NULL,			/* statfs */
	NULL,			/* read_superblock */
	NULL,			/* remount_fs */
	NULL,			/* write_superblock */
	NULL			/* release_superblock */
};

struct ide *ide_table;

static struct ide default_ide_table[NR_IDE_CTRLS] = {
	{ IDE_PRIMARY, "primary", IDE0_BASE, IDE0_CTRL, 0, IDE0_IRQ, 0, 0, &ide0_timer, { 0 }, 0, 0,
		{
			{ IDE_MASTER, "master", "hda", IDE0_MAJOR, 0, IDE_MASTER_MSF, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, {{ 0 }} },
			{ IDE_SLAVE, "slave", "hdb", IDE0_MAJOR, 0, IDE_SLAVE_MSF, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, {{ 0 }} }
		}
	},
	{ IDE_SECONDARY, "secondary", IDE1_BASE, IDE1_CTRL, 0, IDE1_IRQ, 0, 0, &ide1_timer, { 0 }, 0, 0,
		{
			{ IDE_MASTER, "master", "hdc", IDE1_MAJOR, 0, IDE_MASTER_MSF, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, {{ 0 }} },
			{ IDE_SLAVE, "slave", "hdd", IDE1_MAJOR, 0, IDE_SLAVE_MSF, 0, 0, 0, 0, 0, 0, 0, 0, { 0 }, { 0 }, { 0 }, 0, 0, 0, 0, {{ 0 }} }
		}
	}
};

static struct device ide_device[NR_IDE_CTRLS] = {
	{
		"ide0",
		IDE0_MAJOR,
		{ 0, 0, 0, 0, 0, 0, 0, 0 },
		NULL,
		NULL,
		&ata_driver_ops,
		NULL,
		NULL,
		NULL
	},
	{
		"ide1",
		IDE1_MAJOR,
		{ 0, 0, 0, 0, 0, 0, 0, 0 },
		NULL,
		NULL,
		&ata_driver_ops,
		NULL,
		NULL,
		NULL
	}
};

static struct interrupt irq_config_ide[NR_IDE_CTRLS] = {
	{ 0, "ide0", &irq_ide0, NULL },
	{ 0, "ide1", &irq_ide1, NULL }
};

enum { ATA_IRQ14_IDLE, ATA_IRQ14_QUEUED, ATA_IRQ14_FINISHING };
unsigned int ata_irq14_deferred;
unsigned int c7n_deferred_sectors, c7n_pair_timeouts;

static void ata_primary_pair_bh(struct sigcontext *);
static void ata_release_irq14(void);
static void ata_finish_request(struct ide *, struct blk_request *, struct xfer_data *, int);
static struct bh primary_pair_bh = { 0, &ata_primary_pair_bh, NULL };
static struct xfer_data *primary_pair_waiting, *primary_pair_completed;
static unsigned int primary_pair_deadline;

static void ata_identify_device(struct ide *ide, struct ata_drv *drive)
{
	int cmd, status;
	unsigned int flags;

	if((status = ata_select_drv(ide, drive->num, ATA_CHS_MODE, 0))) {
		/* some controllers return 0xFF to indicate a non-drive condition */
		if(status == 0xFF) {
			return;
		}
		printk("WARNING: %s(): error on device '%s'.\n", __FUNCTION__, drive->dev_name);
		ata_error(ide, status);
	}

	cmd = (drive->flags & DRIVE_IS_ATAPI) ? ATAPI_IDENTIFY_PACKET : ATA_IDENTIFY;

	outport_b(ide->base + ATA_FEATURES, 0);
	outport_b(ide->base + ATA_SECCNT, 0);
	outport_b(ide->base + ATA_SECTOR, 0);
	outport_b(ide->base + ATA_LCYL, 0);
	outport_b(ide->base + ATA_HCYL, 0);
	/* Do not let completion wake us before sleep queues the waiter. */
	SAVE_FLAGS(flags); CLI();
	ata_set_timeout(ide, WAIT_FOR_DISK, WAKEUP_AND_RETURN);
	outport_b(ide->base + ATA_COMMAND, cmd);
	if(ide->wait_interrupt) {
		sleep(ide, PROC_UNINTERRUPTIBLE);
	}
	RESTORE_FLAGS(flags);
}

static int identify_drive(struct ide *ide, struct ata_drv *drive)
{
	short int status;
	unsigned char *buffer, *buffer2;
	int n;

	/* read device identification using a 16bit transfer */
	ata_identify_device(ide, drive);
	status = inport_b(ide->base + ATA_STATUS);
	if((status & (ATA_STAT_RDY | ATA_STAT_DRQ)) != (ATA_STAT_RDY | ATA_STAT_DRQ)) {
		return 1;
	}
	if(!(buffer = (void *)kmalloc(ATA_HD_SECTSIZE))) {
		return 1;
	}
	inport_sw(ide->base + ATA_DATA, (void *)buffer, ATA_HD_SECTSIZE / sizeof(short int));

	/* re-read again using a 32bit transfer */
	ata_identify_device(ide, drive);
	status = inport_b(ide->base + ATA_STATUS);
	if((status & (ATA_STAT_RDY | ATA_STAT_DRQ)) != (ATA_STAT_RDY | ATA_STAT_DRQ)) {
		kfree((unsigned int)buffer);
		return 1;
	}
	if(!(buffer2 = (void *)kmalloc(ATA_HD_SECTSIZE))) {
		kfree((unsigned int)buffer);
		return 1;
	}
	inport_sl(ide->base + ATA_DATA, (void *)buffer2, ATA_HD_SECTSIZE / sizeof(unsigned int));

	/* now compare results */
	drive->flags |= DRIVE_HAS_DATA32;
	for(n = 0; n < ATA_HD_SECTSIZE; n++) {
		if(buffer[n] != buffer2[n]) {
			/* not good, fall back to 16bits */
			drive->flags &= ~DRIVE_HAS_DATA32;
			break;
		}
	}
	kfree((unsigned int)buffer2);
	memcpy_b(&drive->ident, (void *)buffer, sizeof(struct ata_drv_ident));
	kfree((unsigned int)buffer);


	/* some basic checks to make sure that data received makes sense */
	if(drive->ident.logic_cyls > 0x7F00 &&
	   drive->ident.logic_heads > 0x7F00 &&
	   drive->ident.logic_spt > 0x7F00 &&
	   drive->ident.buffer_cache > 0x7F00) {
		memset_b(&drive->ident, 0, sizeof(struct ata_drv_ident));
		return 1;
	}

	if(drive->flags & DRIVE_IS_ATAPI) {
		if(((drive->ident.gen_config >> 8) & 0x1F) == ATAPI_IS_CDROM) {
			drive->flags |= DRIVE_IS_CDROM;
		}
		if(drive->ident.gen_config & 0x3) {
			printk("WARNING: %s(): packet size must be 16 bytes!\n");
		}
	}

	/* more checks */
	if(!(drive->flags & DRIVE_IS_CDROM) &&
	   (!drive->ident.logic_cyls ||
	   !drive->ident.logic_heads ||
	   !drive->ident.logic_spt)) {
		memset_b(&drive->ident, 0, sizeof(struct ata_drv_ident));
		return 1;
	}

	return 0;
}

static void get_device_size(struct ata_drv *drive)
{
	if(drive->ident.capabilities & ATA_HAS_LBA) {
		drive->lba_cyls = drive->ident.logic_cyls;
		drive->lba_heads = drive->ident.logic_heads;
		drive->lba_factor = 0;

		while(drive->lba_cyls > 1023) {
			if(drive->lba_heads < 255) {
				drive->lba_cyls >>= 1;
				drive->lba_heads <<= 1;
			} else {
				break;
			}
			drive->lba_factor++;
		}
		drive->nr_sects = drive->ident.tot_sectors | (drive->ident.tot_sectors2 << 16);
	}

	/* some old disk drives (ATA or ATA2) don't specify total sectors */
	if(!(drive->ident.capabilities & ATA_HAS_LBA)) {
		if(drive->nr_sects == 0) {
			drive->nr_sects = drive->ident.logic_cyls * drive->ident.logic_heads * drive->ident.logic_spt;
		}
	}

}

static int get_piomode(struct ata_drv *drive)
{
	int piomode;

	piomode = 0;

	if(drive->ident.fields_validity & ATA_HAS_ADVANCED_PIO) {
		if(drive->ident.adv_pio_modes & 1) {
			piomode = 3;
		}
		if(drive->ident.adv_pio_modes & 2) {
			piomode = 4;
		}
	}

	return piomode;
}

static int get_udma(struct ata_drv *drive)
{
	int n, udma;

	udma = 0;

	/*
	 * The support for DMA is only for drives which already have UDMA
	 * enabled (by BIOS).
	 */
	if(drive->ident.ultradma >> 8) {
		for(n = 7; n >= 0; n--) {
			if((drive->ident.ultradma >> 8) & (1 << n)) {
				udma = n;
				break;
			}
		}
	}

	return udma;
}

static int get_ata(struct ata_drv *drive)
{
	int ata;

	ata = 3;	/* minimum is ATA-3 */
	while(drive->ident.majorver & (1 << (ata + 1))) {
		ata++;
	}

	if(!ata) {
		ata = 1;	/* now minimum is ATA-1 */
		while(drive->ident.majorver & (1 << (ata + 1))) {
			ata++;
		}
	}

	return ata;
}

static void show_capabilities(struct ide *ide, struct ata_drv *drive)
{
	unsigned int cyl, hds, sect;
	__loff_t size;
	int ksize, nrsectors;

	if(!(drive->flags & (DRIVE_IS_DISK | DRIVE_IS_CDROM))) {
		return;
	}

	cyl = drive->ident.logic_cyls;
	hds = drive->ident.logic_heads;
	sect = drive->ident.logic_spt;

	if(drive->ident.fields_validity & ATA_HAS_CURR_VALUES) {
		cyl = drive->ident.cur_log_cyls;
		hds = drive->ident.cur_log_heads;
		sect = drive->ident.cur_log_spt;
	}

	drive->pio_mode = get_piomode(drive);
	drive->udma_mode = get_udma(drive);

	size = (__loff_t)drive->nr_sects * BPS;
	size = size >> 10;
	if(size < 1024) {
		/* the size is less than 1MB (will be reported in KB) */
		ksize = size;
		size = 0;
	} else {
		size = size >> 10;
		ksize = 0;
	}

	printk("%s\t\t\t\t", drive->dev_name);
	printk("%s %s ", ide->name, drive->name);

	if(!(drive->flags & DRIVE_IS_ATAPI)) {
		printk("ATA");
		printk("%d", get_ata(drive));
	} else {
		printk("ATAPI");
	}

	swap_asc_word(drive->ident.model_number, 40);
	if(drive->flags & DRIVE_IS_DISK) {
		if(ksize) {
			printk(" disk drive %dKB\n", ksize);
		} else {
			printk(" disk drive %dMB\n", (unsigned int)size);
		}
		printk("                                model=%s\n", drive->ident.model_number);
		if(drive->nr_sects < ATA_MIN_LBA) {
			printk("\t\t\t\tCHS=%d/%d/%d", cyl, hds, sect);
		} else {
			drive->flags |= DRIVE_REQUIRES_LBA;
			printk("\t\t\t\tsectors=%d", drive->nr_sects);
		}
		printk(" cache=%dKB\n", drive->ident.buffer_cache >> 1);

		/* default values for 'xfer' */
		drive->xfer.read_cmd = ATA_READ_PIO;
		drive->xfer.write_cmd = ATA_WRITE_PIO;
	}

	if(drive->flags & DRIVE_IS_CDROM) {
		printk(" CDROM drive\n");
		printk("\t\t\t\tmodel=%s\n", drive->ident.model_number);
		printk("\t\t\t\tcache=%dKB\n", drive->ident.buffer_cache >> 1);
	}

	/* default common values for 'xfer' */
	drive->xfer.copy_read_fn = inport_sw;
	drive->xfer.copy_write_fn = outport_sw;
	drive->xfer.copy_raw_factor = 2;	/* 16bit */

	drive->multi = 1;
	printk("\t\t\t\tPIO%d", drive->pio_mode);
	if((drive->ident.rw_multiple & 0xFF) > 1) {
		/*
		 * Some very old controllers report a value of 16 here but they
		 * don't support read or write multiple in PIO mode. So far,
		 * I can detect these old controlers because they report a zero
		 * in the Advanced PIO Data Transfer Supported Field (word 64).
		 */
		if(drive->pio_mode > 0) {
			drive->flags |= DRIVE_HAS_RW_MULTIPLE;
			drive->xfer.read_cmd = ATA_READ_MULTIPLE_PIO;
			drive->xfer.write_cmd = ATA_WRITE_MULTIPLE_PIO;
			drive->multi = drive->ident.rw_multiple & 0xFF;
			nrsectors = PAGE_SIZE / ATA_HD_SECTSIZE;
			drive->multi = MIN(drive->multi, nrsectors);
		}
	}

#ifdef CONFIG_PCI
	if(drive->ident.capabilities & ATA_HAS_DMA && drive->ident.ultradma) {
		if(ide->pci_dev && ide->pci_dev->bar[4] > 0) {
			if(drive->flags & DRIVE_IS_DISK) {
				drive->flags |= DRIVE_HAS_DMA;
				drive->xfer.read_cmd = ATA_READ_DMA;
				drive->xfer.write_cmd = ATA_WRITE_DMA;
				printk(", UDMA%d", drive->udma_mode);
			}
		}
	}
#endif /* CONFIG_PCI */

	if(drive->flags & DRIVE_HAS_DATA32) {
		printk(", 32bit");
		drive->xfer.copy_read_fn = inport_sl;
		drive->xfer.copy_write_fn = outport_sl;
		drive->xfer.copy_raw_factor = 4;
	} else {
		printk(", 16bit");
	}
	printk(", multi %d", drive->multi);
	if(drive->flags & DRIVE_HAS_RW_MULTIPLE) {
		printk("(%d)", drive->ident.rw_multiple & 0xFF);
	}

	if(drive->ident.capabilities & ATA_HAS_LBA) {
		drive->flags |= DRIVE_REQUIRES_LBA;
		printk(", LBA");
	}

	printk("\n");
}

static int ata_softreset(struct ide *ide)
{
	int error;
	unsigned short int dev_type;
	unsigned int flags;

	error = 0;

	/* select drive 0 (don't care of ATA_STAT_BSY bit) */
	outport_b(ide->base + ATA_DRVHD, ATA_CHS_MODE);
	ata_delay();

	/* prepare for an interrupt */
	SAVE_FLAGS(flags); CLI();
	ata_set_timeout(ide, WAIT_FOR_DISK, WAKEUP_AND_RETURN);
	outport_b(ide->ctrl + ATA_DEV_CTRL, ATA_DEVCTR_SRST);
	ata_delay();
	outport_b(ide->ctrl + ATA_DEV_CTRL, 0);
	ata_delay();

	/* select drive 0 (don't care of ATA_STAT_BSY bit) */
	outport_b(ide->base + ATA_DRVHD, ATA_CHS_MODE);
	ata_delay();
	if(ide->wait_interrupt) {
		sleep(ide, PROC_UNINTERRUPTIBLE);
	}
	RESTORE_FLAGS(flags);

	if(ata_wait_nobusy(ide)) {
		printk("WARNING: %s(): reset error on ide%d(0).\n", __FUNCTION__, ide->channel);
		error = 1;
	} else {
		/* find out the device type */
		if(inport_b(ide->base + ATA_SECCNT) == 1 && inport_b(ide->base + ATA_SECTOR) == 1) {
			dev_type = (inport_b(ide->base + ATA_HCYL) << 8) | inport_b(ide->base + ATA_LCYL);
			switch(dev_type) {
				case 0xEB14:
					ide->drive[IDE_MASTER].flags |= DRIVE_IS_ATAPI;
					break;
				case 0x0:
				default:
					ide->drive[IDE_MASTER].flags |= DRIVE_IS_DISK;
			}
		}
	}

	/* select drive 1 (don't care of ATA_STAT_BSY bit) */
	outport_b(ide->base + ATA_DRVHD, ATA_CHS_MODE + (1 << 4));
	ata_delay();

	if(ata_wait_nobusy(ide)) {
		printk("WARNING: %s(): reset error on ide%d(1).\n", __FUNCTION__, ide->channel);
		/* select drive 0 (don't care of ATA_STAT_BSY bit) */
		outport_b(ide->base + ATA_DRVHD, ATA_CHS_MODE);
		ata_delay();
		ata_wait_nobusy(ide);
		error |= (1 << 4);
	}

	outport_b(ide->ctrl + ATA_DEV_CTRL, 0);
	ata_delay();
	if(error > 1) {
		return error;
	}

	/* find out the device type */
	if(inport_b(ide->base + ATA_SECCNT) == 1 && inport_b(ide->base + ATA_SECTOR) == 1) {
		dev_type = (inport_b(ide->base + ATA_HCYL) << 8) | inport_b(ide->base + ATA_LCYL);
		switch(dev_type) {
			case 0xEB14:
				ide->drive[IDE_SLAVE].flags |= DRIVE_IS_ATAPI;
				break;
			case 0x0:
			default:
				ide->drive[IDE_SLAVE].flags |= DRIVE_IS_DISK;
		}
	}

	return error;
}

static void sector2chs(__off_t offset, int *cyl, int *head, int *sector, struct ata_drv_ident *ident)
{
	int r;

	*cyl = offset / (ident->logic_spt * ident->logic_heads);
	r = offset % (ident->logic_spt * ident->logic_heads);
	*head = r / ident->logic_spt;
	*sector = (r % ident->logic_spt) + 1;
}

static void ata_primary_pair_irq(struct ide *ide, struct xfer_data *xd, unsigned int window)
{
	int status;

	/* A nested PIT IRQ can output a sample. Callouts stay deferred. */
	primary_pair_waiting = NULL;
	ide->irq_timeout = ide->wait_interrupt = 0;
	if(ata_pio_read_pair_transfer(ide, xd, &status)) {
		primary_pair_completed = xd;
		ata_irq14_deferred = ATA_IRQ14_QUEUED;
		primary_pair_bh.flags |= BH_ACTIVE;
		covox_pio_end(window);
		return;
	}
	covox_pio_end(window);
	ata_finish_request(ide, (struct blk_request *)ide->device->requests_queue,
	                   xd, ata_pio_read_pair_error(ide, xd, status));
}

/* For an exclusive ISA pair, admit the PIT leaf before the PIC EOIs.
 * The PIT window has already blocked the cascade when this masks IRQ14.
 * Keep that slave mask in place through completion and timeout rearm. */
int ata_irq14_early(void)
{
	struct interrupt *irq = &irq_config_ide[IDE_PRIMARY];
	struct xfer_data *xd = primary_pair_waiting;
	unsigned int window;

	if(!xd || covox_pio_opt_in != COVOX_PIO_COMPACT || covox_pio_trace ||
	   irq_table[IDE0_IRQ] != irq || irq->next) {
		return 0;
	}
	window = covox_pio_begin_extended();
	if(!window) return 0;

	pic_write_mask(PIC_SLAVE, pic_slave_mask | (1U << (IDE0_IRQ & 7)));
	ack_pic_irq(IDE0_IRQ);
	kstat.irqs++;
	irq->ticks++;
	ata_primary_pair_irq(&ide_table[IDE_PRIMARY], xd, window);
	if(!ata_irq14_deferred) enable_irq(IDE0_IRQ);
	return 1;
}

void irq_ide0(int num, struct sigcontext *sc)
{
	struct ide *ide;
	struct xfer_data *xd;

	ide = &ide_table[IDE_PRIMARY];
	if((xd = primary_pair_waiting)) {
		ata_primary_pair_irq(ide, xd, 0);
		return;
	}
	if(!ide->wait_interrupt) {
		printk("WARNING: %s(): unexpected interrupt!\n", __FUNCTION__);
	} else {
		ide->irq_timeout = ide->wait_interrupt = 0;
		ata_end_request(ide);
	}
}

void irq_ide1(int num, struct sigcontext *sc)
{
	struct ide *ide;

	ide = &ide_table[IDE_SECONDARY];
	if(!ide->wait_interrupt) {
		printk("WARNING: %s(): unexpected interrupt!\n", __FUNCTION__);
	} else {
		ide->irq_timeout = ide->wait_interrupt = 0;
		ata_end_request(ide);
	}
}

extern unsigned int c7_ata_timeouts;

/* Publish the deadline and owner before dispatching or unmasking IRQ14.
 * The current owner retires the deadline by clearing primary_pair_waiting. */
void ata_arm_read_pair_timeout(struct ide *ide, struct xfer_data *xd)
{
	int continuing = ata_irq14_deferred == ATA_IRQ14_FINISHING && xd->read_pair_left == 1;

	if(ide->channel != IDE_PRIMARY || ide->irq != IDE0_IRQ || ide->pci_dev ||
	   (!continuing && (covox_pio_opt_in != COVOX_PIO_COMPACT || covox_pio_trace ||
	                    ide->irq_timeout)) ||
	   irq_table[IDE0_IRQ] != &irq_config_ide[IDE_PRIMARY] ||
	   irq_config_ide[IDE_PRIMARY].next) {
		ata_set_timeout(ide, WAIT_FOR_DISK, 0);
		return;
	}
	ide->creq.arg = 0;
	ide->wait_interrupt = ide->base;
	primary_pair_deadline = CURRENT_TICKS + WAIT_FOR_DISK;
	primary_pair_waiting = xd;
}

static int ata_primary_pair_due(void)
{
	/* A sector timeout is much shorter than half the tick counter range. */
	return primary_pair_waiting && CURRENT_TICKS - primary_pair_deadline < 0x80000000U;
}

/* The ordinary timer bottom half checks the current sector in place. */
void ata_primary_pair_tick(void)
{
	struct ide *ide;
	unsigned int flags;

	if(!ata_primary_pair_due()) return;
	SAVE_FLAGS(flags); CLI();
	/* IRQ14 may have completed or advanced the pair before IF was cleared. */
	if(ata_irq14_deferred || !ata_primary_pair_due()) {
		RESTORE_FLAGS(flags);
		return;
	}

	/* Hold the line through status recovery while other interrupts run. */
	disable_irq(IDE0_IRQ);
	ata_irq14_deferred = ATA_IRQ14_FINISHING;
	ide = &ide_table[IDE_PRIMARY];
	primary_pair_waiting = NULL;
	c7n_pair_timeouts++;
	c7_ata_timeouts++;
	ide->irq_timeout = 1;
	ide->wait_interrupt = 0;
	RESTORE_FLAGS(flags);
	ata_end_request(ide);
	ata_release_irq14();
}

void ide0_timer(unsigned int arg)
{
	struct ide *ide;
	unsigned int flags;

	ide = &ide_table[IDE_PRIMARY];
	SAVE_FLAGS(flags); CLI();
	/* A dequeued legacy timer must not claim the pair or its completion. */
	if(primary_pair_waiting || ata_irq14_deferred) {
		RESTORE_FLAGS(flags);
		return;
	}
	c7_ata_timeouts++;
	ide->irq_timeout = 1;
	ide->wait_interrupt = 0;
	RESTORE_FLAGS(flags);
	ata_end_request(ide);
}

void ide1_timer(unsigned int arg)
{
	struct ide *ide;

	ide = &ide_table[IDE_SECONDARY];
	c7_ata_timeouts++;
	ide->irq_timeout = 1;
	ide->wait_interrupt = 0;
	ata_end_request(ide);
}

void ata_error(struct ide *ide, int status)
{
	int error;

	if(status & ATA_STAT_ERR) {
		error = inport_b(ide->base + ATA_ERROR);
		if(error) {
			printk("error=0x%x [", error);
			if(error & ATA_ERR_AMNF) {
				printk("address mark not found, ");
			}
			if(error & ATA_ERR_TK0NF) {
				printk("track 0 not found (no media) or media error, ");
			}
			if(error & ATA_ERR_ABRT) {
				printk("command aborted, ");
			}
			if(error & ATA_ERR_MCR) {
				printk("media change requested, ");
			}
			if(error & ATA_ERR_IDNF) {
				printk("id mark not found, ");
			}
			if(error & ATA_ERR_MC) {
				printk("media changer, ");
			}
			if(error & ATA_ERR_UNC) {
				printk("uncorrectable data, ");
			}
			if(error & ATA_ERR_BBK) {
				printk("bad block, ");
			}
			printk("]");
		}
	}
	if(status & ATA_STAT_DWF) {
		printk("device fault, ");
	}
	if(status & ATA_STAT_BSY) {
		printk("device busy, ");
	}
	printk("\n");
}

unsigned int c7_ata_slow, c7_ata_max_poll, c7_ata_poll_fail, c7_ata_timeouts;
static void c7_ata_poll(unsigned int n, int failed)
{
	if(n > 1) c7_ata_slow++;
	if(n > c7_ata_max_poll) c7_ata_max_poll = n;
	if(failed) c7_ata_poll_fail++;
}

void ata_delay(void)
{
	int n;

	for(n = 0; n < 10000; n++) {
		NOP();
	}
}

void ata_wait400ns(struct ide *ide)
{
	int n;

	/* wait 400ns */
	for(n = 0; n < 4; n++) {
		inport_b(ide->ctrl + ATA_ALT_STATUS);
	}
}

int ata_wait_nobusy(struct ide *ide)
{
	int n, retries, status;

	status = 0;
	SET_ATA_RDY_RETR(retries);

	for(n = 0; n < retries; n++) {
		status = inport_b(ide->base + ATA_STATUS);
		if(!(status & ATA_STAT_BSY)) {
			c7_ata_poll(n + 1, 0);
			return 0;
		}
		ata_delay();
	}
	c7_ata_poll(n, 1);
	return status;
}

int ata_wait_state(struct ide *ide, unsigned char state)
{
	int n, retries, status;

	status = 0;
	SET_ATA_RDY_RETR(retries);

	for(n = 0; n < retries; n++) {
		status = inport_b(ide->base + ATA_STATUS);
		if(!(status & ATA_STAT_BSY)) {
			if(status & (ATA_STAT_ERR | ATA_STAT_DWF)) {
				c7_ata_poll(n + 1, 1);
				return status;
			}
			if(status & state) {
				c7_ata_poll(n + 1, 0);
				return 0;
			}
		}
		ata_delay();
	}

	c7_ata_poll(n, 1);
	return status ? status : ATA_STAT_BSY;
}

static int ata_select_drv_poll(struct ide *, int, int, unsigned char);

int ata_io(struct ide *ide, struct ata_drv *drive, __off_t offset, int nrsectors)
{
	int cyl, low, mid, high, head, mode, status, pio_read;
	unsigned int window = 0, probe = 0;

	if(drive->flags & DRIVE_REQUIRES_LBA) {
		mode = ATA_LBA_MODE;
		head = offset >> 24;
		low = offset & 0xFF;
		mid = (offset >> 8) & 0xFF;
		high = (offset >> 16) & 0xFF;
	} else {
		mode = ATA_CHS_MODE;
		sector2chs(offset, &cyl, &head, &low, &drive->ident);
		mid = cyl & 0xFF;
		high = cyl >> 8;
	}

	pio_read = (covox_pio_opt_in == COVOX_PIO_COMPACT || covox_pio_trace) &&
	           !ide->irq_timeout &&
	           (drive->xd.cmd == ATA_READ_PIO || drive->xd.cmd == ATA_READ_MULTIPLE_PIO);
	/* Keep the select window open for the five task-file writes. Only
	 * the PIT audio IRQ can run here; timeout and dispatch stay outside. */
	if(pio_read && covox_pio_opt_in == COVOX_PIO_COMPACT) {
		window = covox_pio_begin_taskfile();
	}
	if(window) {
		status = ata_select_drv_poll(ide, drive->num, mode, head);
	} else {
		status = ata_select_drv(ide, drive->num, mode, head);
	}
	if(!status) {
		if(pio_read && !window && covox_pio_trace) {
			probe = covox_pio_probe_begin(COVOX_PIO_PROBE_TASKFILE);
		}
		/* Cylinder/sector and LBA addressing share these task-file ports. */
		outport_b(ide->base + ATA_FEATURES, 0);
		outport_b(ide->base + ATA_SECCNT, nrsectors);
		outport_b(ide->base + ATA_SECTOR, low);
		outport_b(ide->base + ATA_LCYL, mid);
		outport_b(ide->base + ATA_HCYL, high);
		if(probe) covox_pio_probe_end(COVOX_PIO_PROBE_TASKFILE, probe);
	}
	if(window) covox_pio_end(window);
	if(!status) return 0;

	printk("WARNING: %s(): %s: drive not ready.\n", __FUNCTION__, drive->dev_name);
	return -EIO;
}

int ata_set_timeout(struct ide *ide, int timeout, int reason)
{
	unsigned int probe = 0;
	int error;

	if(covox_pio_trace && !reason && !ide->irq_timeout) {
		probe = covox_pio_probe_begin(COVOX_PIO_PROBE_TIMEOUT);
	}
	ide->wait_interrupt = ide->base;
	ide->creq.fn = ide->timer_fn;
	ide->creq.arg = reason;
	error = add_callout(&ide->creq, timeout);
	if(probe) covox_pio_probe_end(COVOX_PIO_PROBE_TIMEOUT, probe);
	return error;
}

void ata_end_request(struct ide *ide)
{
	struct blk_request *br;
	struct xfer_data *xd;

	if(!ide->irq_timeout) {
		del_callout(&ide->creq);
	}

	if(ide->creq.arg == WAKEUP_AND_RETURN) {
		wakeup(ide);
		return;
	}

	if((br = (struct blk_request *)ide->device->requests_queue)) {
		if(br->status != BR_PROCESSING) {	/* FIXME: needed? */
			printk("WARNING: block request: flag is %d in block %d.\n", br->status, br->block);
		}

		xd = (struct xfer_data *)br->device->xfer_data;
		ata_finish_request(ide, br, xd, xd->rw_end_fn(ide, xd));
	}
}

static void ata_finish_request(struct ide *ide, struct blk_request *br, struct xfer_data *xd, int error)
{
	struct blk_request *group, *notify;
	struct device *device;
	unsigned int flags;
	int more_requests;

	device = br->device;
	notify = NULL;
	SAVE_FLAGS(flags); CLI();
	br->errno = error;
	if(error < 0 || xd->count == xd->sectors_to_io) {
		ide->device->requests_queue = (void *)br->next;
		br->status = BR_COMPLETED;
		if((group = br->head_group)) {
			group->left--;
			if(error < 0 && group->errno >= 0) group->errno = error;
			if(!group->left) notify = group;
		} else {
			notify = br;
		}
	}
	more_requests = br->next != NULL;
	RESTORE_FLAGS(flags);

	if(notify) wakeup(notify);
	/* Continue servicing the queue after reporting a failed request. */
	if(more_requests) run_blk_request(device);
}

/* Release the PIC mask only after the next expected sector has an owner. */
static void ata_release_irq14(void)
{
	unsigned int flags;

	SAVE_FLAGS(flags); CLI();
	ata_irq14_deferred = ATA_IRQ14_IDLE;
	enable_irq(IDE0_IRQ);
	RESTORE_FLAGS(flags);
}

static void ata_primary_pair_bh(struct sigcontext *sc)
{
	struct ide *ide;
	struct ata_drv *drive;
	struct blk_request *br;
	struct xfer_data *xd;
	unsigned int flags;
	int error;

	SAVE_FLAGS(flags); CLI();
	if(ata_irq14_deferred != ATA_IRQ14_QUEUED) {
		RESTORE_FLAGS(flags);
		return;
	}
	ata_irq14_deferred = ATA_IRQ14_FINISHING;
	xd = primary_pair_completed;
	RESTORE_FLAGS(flags);

	ide = &ide_table[IDE_PRIMARY];
	br = (struct blk_request *)ide->device->requests_queue;
	c7n_deferred_sectors++;
	ata_pio_read_pair_advance(xd);

	if(xd->read_pair_left) {
		/* IRQ14 may already be pending for the second sector. */
		SAVE_FLAGS(flags); CLI();
		br->errno = 0;
		ata_arm_read_pair_timeout(ide, xd);
		ata_release_irq14();
		RESTORE_FLAGS(flags);
		return;
	}

	if(xd->count < xd->sectors_to_io) {
		drive = &ide->drive[GET_DRIVE_NUM(xd->dev)];
		SAVE_FLAGS(flags); CLI();
		br->errno = 0;
		error = drive->read_fn(ide, drive, xd);
		ata_release_irq14();
		RESTORE_FLAGS(flags);
		if(error) ata_finish_request(ide, br, xd, error);
		return;
	}

	ata_release_irq14();
	ata_finish_request(ide, br, xd, xd->sectors_to_io * ATA_HD_SECTSIZE);
}

static int ata_select_drv_poll(struct ide *ide, int drive, int mode, unsigned char lba28_head)
{
	int n, status;

	status = 0;

	for(n = 0; n < MAX_IDE_ERR; n++) {
		if((status = ata_wait_nobusy(ide))) {
			continue;
		}
		break;
	}
	if(status) {
		return status;
	}

	/* 0x80 and 0x20 are for the obsolete bits #7 and #5 respectively */
	outport_b(ide->base + ATA_DRVHD, 0x80 | 0x20 | (mode + (drive << 4)) | lba28_head);
	ata_wait400ns(ide);

	for(n = 0; n < MAX_IDE_ERR; n++) {
		if((status = ata_wait_nobusy(ide))) {
			continue;
		}
		break;
	}

	return status;
}

/* Pure PIO polling only; no scheduler, error logging or queue changes. */
int ata_select_drv(struct ide *ide, int drive, int mode, unsigned char lba28_head)
{
    unsigned int window = ide->irq_timeout ? 0 : covox_pio_begin_extended();
    int status = ata_select_drv_poll(ide, drive, mode, lba28_head);
    covox_pio_end(window);
    return status;
}

struct ide *get_ide_controller(__dev_t dev)
{
	int controller;

	if(MAJOR(dev) == IDE0_MAJOR) {
		controller = IDE_PRIMARY;
	} else {
		if(MAJOR(dev) == IDE1_MAJOR) {
			controller = IDE_SECONDARY;
		} else {
			return NULL;
		}
	}
	return &ide_table[controller];
}

/* set default values */
void ide_table_init(struct ide *ide, int channel)
{
	memcpy_b(ide, &default_ide_table[channel], sizeof(struct ide));
}

int ata_channel_init(struct ide *ide)
{
	int drv_num;
	int devices, errno;
	struct ata_drv *drive;

	if(!register_irq(ide->irq, &irq_config_ide[ide->channel])) {
		enable_irq(ide->irq);
	}

	ide->device = &ide_device[ide->channel];
	errno = ata_softreset(ide);
	devices = 0;

	ide_device[ide->channel].blksize = (unsigned int *)kmalloc(MAX_MINORS * sizeof(unsigned int));
	ide_device[ide->channel].device_data = (unsigned int *)kmalloc(MAX_MINORS * sizeof(unsigned int));
	memset_l(ide_device[ide->channel].blksize, 0, MAX_MINORS);
	memset_l(ide_device[ide->channel].device_data, 0, MAX_MINORS);

	for(drv_num = IDE_MASTER; drv_num <= IDE_SLAVE; drv_num++) {
		/*
		 * ata_softreset() returns error in the low nibble for master
		 * devices, and in the high nibble for slave devices.
		 */
		if(!(errno & (1 << (drv_num * 4)))) {
			drive = &ide->drive[drv_num];
			if(!(identify_drive(ide, drive))) {
				get_device_size(drive);
				show_capabilities(ide, drive);
				SET_MINOR(ide_device[ide->channel].minors, drv_num << drive->minor_shift);
				ide_device[ide->channel].blksize[drv_num << drive->minor_shift] = BLKSIZE_1K;
				if(!devices) {
					register_device(BLK_DEV, &ide_device[ide->channel]);
				}
				if(drive->flags & DRIVE_IS_DISK) {
					if(!ata_hd_init(ide, drive)) {
						devices++;
					}
				}
				if(drive->flags & DRIVE_IS_CDROM) {
					if(!atapi_cd_init(ide, drive)) {
						devices++;
					}
				}
			}
		}
	}

	if(!devices) {
		disable_irq(ide->irq);
		unregister_irq(ide->irq, &irq_config_ide[ide->channel]);
		kfree((unsigned int)ide_device[ide->channel].blksize);
		kfree((unsigned int)ide_device[ide->channel].device_data);
	}

	return devices;
}

int ata_open(struct inode *i, struct fd *f)
{
	struct ide *ide;
	struct ata_drv *drive;

	if(!(ide = get_ide_controller(i->rdev))) {
		return -EINVAL;
	}

	if(!get_device(BLK_DEV, i->rdev)) {
		return -ENXIO;
	}

	drive = &ide->drive[GET_DRIVE_NUM(i->rdev)];
	return drive->ops->open(i, f);
}

int ata_close(struct inode *i, struct fd *f)
{
	struct ide *ide;
	struct ata_drv *drive;

	if(!(ide = get_ide_controller(i->rdev))) {
		return -EINVAL;
	}

	if(!get_device(BLK_DEV, i->rdev)) {
		return -ENXIO;
	}

	drive = &ide->drive[GET_DRIVE_NUM(i->rdev)];
	return drive->ops->close(i, f);
}

int ata_read(__dev_t dev, __blk_t block, char *buffer, int blksize)
{
	struct ide *ide;
	struct ata_drv *drive;

	if(!(ide = get_ide_controller(dev))) {
		printk("%s(): no ide controller!\n", __FUNCTION__);
		return -EINVAL;
	}

	if(!get_device(BLK_DEV, dev)) {
		return -ENXIO;
	}

	drive = &ide->drive[GET_DRIVE_NUM(dev)];
	return drive->ops->read_block(dev, block, buffer, blksize);
}

int ata_write(__dev_t dev, __blk_t block, char *buffer, int blksize)
{
	struct ide *ide;
	struct ata_drv *drive;

	if(!(ide = get_ide_controller(dev))) {
		printk("%s(): no ide controller!\n", __FUNCTION__);
		return -EINVAL;
	}

	if(!get_device(BLK_DEV, dev)) {
		return -ENXIO;
	}

	drive = &ide->drive[GET_DRIVE_NUM(dev)];
	return drive->ops->write_block(dev, block, buffer, blksize);
}

int ata_ioctl(struct inode *i, struct fd *f, int cmd, unsigned int arg)
{
	struct ide *ide;
	struct ata_drv *drive;

	if(!(ide = get_ide_controller(i->rdev))) {
		return -EINVAL;
	}

	if(!get_device(BLK_DEV, i->rdev)) {
		return -ENXIO;
	}

	drive = &ide->drive[GET_DRIVE_NUM(i->rdev)];
	return drive->ops->ioctl(i, f, cmd, arg);
}

__loff_t ata_llseek(struct inode *i, __loff_t offset)
{
	struct ide *ide;
	struct ata_drv *drive;

	if(!(ide = get_ide_controller(i->rdev))) {
		return -EINVAL;
	}

	if(!get_device(BLK_DEV, i->rdev)) {
		return -ENXIO;
	}

	drive = &ide->drive[GET_DRIVE_NUM(i->rdev)];
	return drive->ops->llseek(i, offset);
}

void ata_init(void)
{
	int channel;
	struct ide *ide;

	ide_table = (struct ide *)kmalloc(sizeof(struct ide) * NR_IDE_CTRLS);
	memset_b(ide_table, 0, PAGE_SIZE);
	channel = IDE_PRIMARY;

#ifdef CONFIG_PCI
	channel = ata_pci(ide_table);
#endif /* CONFIG_PCI */

	/* ISA addresses are discarded if ide_pci() found a controller */
	channel = channel ? NR_IDE_CTRLS : IDE_PRIMARY;
	ide = ide_table;
	while(channel < NR_IDE_CTRLS) {
		ide_table_init(ide, channel);
		printk("ide%d	  0x%04x-0x%04x    %d\t", channel, ide->base, ide->base + IDE_BASE_LEN, ide->irq);
		printk("ISA IDE controller\n");
		if(!ata_channel_init(ide)) {
			printk("\t\t\t\tno drives detected\n");
		} else if(channel == IDE_PRIMARY && ide->irq == IDE0_IRQ) {
			add_bh(&primary_pair_bh);
		}
		channel++;
		ide++;
	}
}
