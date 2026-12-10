/*
 * fiwix/kernel/sched.c
 *
 * Copyright 2018-2022, Jordi Sanfeliu. All rights reserved.
 * Distributed under the terms of the Fiwix License.
 */

#include <fiwix/asm.h>
#include <fiwix/kernel.h>
#include <fiwix/sched.h>
#include <fiwix/process.h>
#include <fiwix/sleep.h>
#include <fiwix/segments.h>
#include <fiwix/timer.h>
#include <fiwix/pic.h>
#include <fiwix/stdio.h>
#include <fiwix/string.h>
#include <fiwix/mm.h>
#include <fiwix/errno.h>
#include <fiwix/io-perm.h>
#include <fiwix/vm86.h>

extern struct seg_desc gdt[NR_GDT_ENTRIES];
int need_resched = 0;
static struct i386_hw_tss perf_hw_tss;
static int perf_hw_deny_all;

static void context_switch(struct proc *next)
{
	struct proc *prev;

	CLI();
	kstat.ctxt++;
	prev = current;
	set_tss(next);
	current = next;
	do_switch(&prev->tss.esp, &prev->tss.eip, next->tss.esp, next->tss.eip, next->tss.cr3, TSS);
	STI();
}

void set_tss(struct proc *p)
{
	struct seg_desc *g;

	g = &gdt[TSS / sizeof(struct seg_desc)];

	/* Software context remains private. Only the ring transition stack
	 * and I/O permission map are consumed by the CPU's hardware TSS. */
	perf_hw_tss.state = p->tss;
	perf_io_load(&perf_hw_tss, p->io_perm, &perf_hw_deny_all);
	g->sd_lobase = (unsigned int)&perf_hw_tss;
	g->sd_loflags = SD_TSSPRESENT;
	g->sd_hibase = (char)(((unsigned int)&perf_hw_tss) >> 24);
}

/* Called after successful ioperm; shared TSS already loaded by TR. */
void perf_sync_ioperm(void)
{
    unsigned int flags;
    SAVE_FLAGS(flags); CLI();
    perf_io_load(&perf_hw_tss, current->io_perm, &perf_hw_deny_all);
    RESTORE_FLAGS(flags);
}

/* VM86 must trap even ports the protected-mode monitor has permission for.
 * Both callers run with interrupts disabled and return before scheduling. */
void vm86_set_stack(unsigned int sp, int guest)
{
    static unsigned char *const deny[IO_MAP_PAGES];

    perf_hw_tss.state.esp0 = sp;
    perf_io_load(&perf_hw_tss, guest ? deny : current->io_perm, &perf_hw_deny_all);
}

/* Round Robin algorithm */
void do_sched(void)
{
	int count;
	struct proc *p, *first, *selected;

	need_resched = 0;
	for(;;) {
		count = -1;
		selected = &proc_table[IDLE];

		/*
		 * Since interrupts are enabled, new processes may be added to
		 * the front of the run queue during iteration. That's why we
		 * must first preserve a safe initial value for 'p'.
		 */
		CLI();
		p = first = proc_run_head;
		STI();
		while(p) {
			if(!(p->flags & PF_SWAPPIN) && p->cpu_count > count) {
				count = p->cpu_count;
				selected = p;
			}
			p = p->next_run;
		}
		if(count) {
			break;
		}

		/* reassigns new quantum to all running processes */
		CLI();
		p = first = proc_run_head;
		STI();
		while(p) {
			p->cpu_count = p->priority;
			p = p->next_run;
		}
	}
	if(current != selected) {
		context_switch(selected);
	}
}

/* The assembly caller supplies the original saved CS. A nested kernel
 * return must never mark a process safe. The flag is cleared before user
 * execution resumes, and never copied into a child by fork. */
void perf_swap_schedule(unsigned int cs)
{
    int safe=(cs & 3U)==3U && !(current->flags & PF_KPROC);
    if(safe) current->flags|=PF_SWAPSAFE;
    do_sched();
    if(safe) current->flags&=~PF_SWAPSAFE;
}

void sched_init(void)
{
	get_system_time();

	/* this should be more unpredictable */
	kstat.random_seed = CURRENT_TIME;
}
