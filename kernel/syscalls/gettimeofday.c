/*
 * fiwix/kernel/syscalls/gettimeofday.c
 *
 * Copyright 2018, Jordi Sanfeliu. All rights reserved.
 * Distributed under the terms of the Fiwix License.
 */

#include <fiwix/kernel.h>
#include <fiwix/asm.h>
#include <fiwix/fs.h>
#include <fiwix/process.h>
#include <fiwix/time.h>
#include <fiwix/timer.h>

#ifdef __DEBUG__
#include <fiwix/stdio.h>
#endif /*__DEBUG__ */

int sys_gettimeofday(struct timeval *tv, struct timezone *tz)
{
	int errno;
 unsigned int flags, seconds, usec;

#ifdef __DEBUG__
	printk("(pid %d) sys_gettimeofday()\n", current->pid);
#endif /*__DEBUG__ */

	if(tv) {
		if((errno = check_user_area(VERIFY_WRITE, tv, sizeof(struct timeval)))) {
			return errno;
		}
        SAVE_FLAGS(flags); CLI();
        seconds = CURRENT_TIME;
        usec = ((CURRENT_TICKS % HZ) * 1000000) / HZ + gettimeoffset();
        RESTORE_FLAGS(flags);
        if(usec >= 1000000) { seconds++; usec -= 1000000; }
        /* Do not touch user pages while interrupts are disabled. */
        tv->tv_sec = seconds;
        tv->tv_usec = usec;
	}
	if(tz) {
		if((errno = check_user_area(VERIFY_WRITE, tz, sizeof(struct timezone)))) {
			return errno;
		}
		tz->tz_minuteswest = kstat.tz_minuteswest;
		tz->tz_dsttime = kstat.tz_dsttime;
	}
	return 0;
}
