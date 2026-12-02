/* Native Book386 OPL3 character device. Distributed under the Fiwix License. */
#include <fiwix/asm.h>
#include <fiwix/devices.h>
#include <fiwix/fs.h>
#include <fiwix/fd.h>
#include <fiwix/fcntl.h>
#include <fiwix/process.h>
#include <fiwix/errno.h>
#include <fiwix/stdio.h>
#include <fiwix/opl3.h>
#include "opl3-core.inc"

static struct fd *owner;

static int opl3_open(struct inode *i, struct fd *f)
{
	unsigned int flags;
	if(MINOR(i->rdev) != OPL3_MINOR) return -ENXIO;
	if(!IS_SUPERUSER) return -EPERM;
	if((f->flags & O_ACCMODE) == O_RDONLY) return -EINVAL;
	SAVE_FLAGS(flags); CLI();
	if(owner) { RESTORE_FLAGS(flags); return -EBUSY; }
	owner = f;
	RESTORE_FLAGS(flags);
	opl3_reset_chip();
	return 0;
}

static int opl3_close(struct inode *i, struct fd *f)
{
	if(owner != f) return -EBADF;
	opl3_reset_chip();
	owner = 0;
	return 0;
}

static int opl3_write(struct inode *i, struct fd *f, const char *buffer, __size_t count)
{
	unsigned char packet[OPL3_BATCH * 3];
	unsigned int n, flags, reg;
	if(owner != f) return -EBADF;
	if(count > sizeof(packet) || count % 3) return -EINVAL;
	/* Snapshot user memory before touching the chip; faults may sleep. */
	for(n = 0; n < count; n++) packet[n] = buffer[n];
	for(n = 0; n < count; n += 3) {
		reg = packet[n] | ((unsigned int)packet[n + 1] << 8);
		if(!opl3_valid(reg, packet[n + 2])) return -EINVAL;
	}
	/* Single CPU, non-preemptible kernel; serialize the register pairs. */
	for(n = 0; n < count; n += 3) {
		reg = packet[n] | ((unsigned int)packet[n + 1] << 8);
		SAVE_FLAGS(flags); CLI();
		opl3_reg(reg, packet[n + 2], 0);
		RESTORE_FLAGS(flags);
	}
	return count;
}

static int opl3_ioctl(struct inode *i, struct fd *f, int cmd, unsigned int arg)
{
	if(owner != f) return -EBADF;
	if(cmd != OPL3_RESET || arg) return -EINVAL;
	opl3_reset_chip();
	return 0;
}

static struct fs_operations opl3_ops = {
	.open = opl3_open,
	.close = opl3_close,
	.write = opl3_write,
	.ioctl = opl3_ioctl
};
static struct device opl3_device = {
	.name = "opl3",
	.major = OPL3_MAJOR,
	.minors = { 1 },
	.ops = &opl3_ops
};

void opl3_init(void)
{
	unsigned int flags;
	int detected;
	SAVE_FLAGS(flags); CLI();
	detected = opl3_detect();
	RESTORE_FLAGS(flags);
	if(!detected) {
		printk("opl3: no compatible OPL3 at 0x388 (optional)\n");
		return;
	}
	if(register_device(CHR_DEV, &opl3_device)) {
		printk("opl3: device registration failed\n");
		return;
	}
	opl3_reset_chip();
	printk("opl3      0x0388-0x038b     -       18 voices (OPL3-compatible)\n");
}
