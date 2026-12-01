/*
 * fiwix/kernel/syscalls/ioperm.c
 *
 * Copyright 2018-2022, Jordi Sanfeliu. All rights reserved.
 * Distributed under the terms of the Fiwix License.
 */

#include <fiwix/process.h>
#include <fiwix/errno.h>
#include <fiwix/mm.h>
#include <fiwix/string.h>
#include <fiwix/io-perm.h>

#ifdef __DEBUG__
#include <fiwix/stdio.h>
#endif /*__DEBUG__ */

/*
 * This sys_ioperm() implementation, unlike what Linux 2.0 API said, covers all
 * the I/O address space. That is, up to 65536 I/O ports can be specified using
 * this system call, which makes sys_iopl() not needed anymore.
 */
int sys_ioperm(unsigned int from, unsigned int num, int turn_on)
{
	int ret;

#ifdef __DEBUG__
	printk("(pid %d) sys_ioperm(0x%08x, 0x%08x, 0x%08x)\n", current->pid, from, num, turn_on);
#endif /*__DEBUG__ */

	if(!IS_SUPERUSER) {
		return -EPERM;
	}
	ret = perf_io_update(current->io_perm, from, num, turn_on != 0);
	if(ret) return ret;
	perf_sync_ioperm();

	return 0;
}
