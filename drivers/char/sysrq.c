/*
 * fiwix/drivers/char/sysrq.c
 *
 * Copyright 2021, Jordi Sanfeliu. All rights reserved.
 * Distributed under the terms of the Fiwix License.
 */

#include <fiwix/asm.h>
#include <fiwix/sysrq.h>
#include <fiwix/traps.h>
#include <fiwix/stdio.h>
#include <fiwix/string.h>
#include <fiwix/sleep.h>
#include <fiwix/sched.h>
#include <fiwix/mm.h>
#include <fiwix/kernel.h>
#include <fiwix/ata.h>
#include <fiwix/blk_queue.h>
#include <fiwix/covox.h>
#include <fiwix/irq.h>

extern unsigned int c7j_read_pairs, c7j_read_pair_fallbacks;
extern unsigned int c7n_deferred_sectors, c7n_pair_timeouts;
extern unsigned int c7_ata_slow, c7_ata_max_poll, c7_ata_poll_fail, c7_ata_timeouts;
static unsigned int c7_key_eip, c7_key_cs, c7_key_flags;
int c7_diag(char *b)
{
	unsigned int flags; int n, k; struct ide *ide; struct blk_request *br; struct proc *p; int seen=0;
	SAVE_FLAGS(flags); CLI();
	n = sprintk(b, "C7D ticks=%u switches=%u irqs=%u free_pages=%d buffers_kb=%d cache_kb=%d dirty_kb=%d\n", kstat.ticks, kstat.ctxt, kstat.irqs, kstat.free_pages, kstat.buffers_size, kstat.cached, kstat.dirty_buffers);
	n += sprintk(b+n, "Current pid=%d state=%d flags=%x sleep=%x last_key_eip=%x cs=%x flags=%x\n", current->pid, current->state, current->flags, (unsigned int)current->sleep_address, c7_key_eip, c7_key_cs, c7_key_flags);
	n += sprintk(b+n, "ATA paired_reads=%u pair_fallbacks=%u\n", c7j_read_pairs, c7j_read_pair_fallbacks);
	n += sprintk(b+n, "ATA deferred_pair_sectors=%u deferred_pair_timeouts=%u\n", c7n_deferred_sectors, c7n_pair_timeouts);
	n += sprintk(b+n, "ATA slow_polls=%u max_polls=%u poll_fail=%u timeouts=%u\n", c7_ata_slow,c7_ata_max_poll,c7_ata_poll_fail,c7_ata_timeouts);
	if(ide_table) for(k=0;k<NR_IDE_CTRLS;k++) {
		ide=&ide_table[k]; if(!ide->device) continue;
		br=(struct blk_request *)ide->device->requests_queue;
		n += sprintk(b+n, "IDE%d wait=%x timeout=%d request=%x block=%u status=%d\n", k, ide->wait_interrupt, ide->irq_timeout, (unsigned int)br, br?br->block:0, br?br->status:0);
	}
	n += covox_diag(b+n);
	if(proc_table_head) {
		FOR_EACH_PROCESS(p) {
			if(p->state==PROC_SLEEPING && (p->flags & PF_NOTINTERRUPT)) {
				n += sprintk(b+n, "Blocked pid=%d sleep=%x flags=%x\n", p->pid, (unsigned int)p->sleep_address, p->flags);
				if(++seen==8) break;
			}
			p=p->next;
		}
	}
	RESTORE_FLAGS(flags); return n;
}
void c7_emergency(unsigned int eip, unsigned int cs, unsigned int fl, int stop)
{
	static char snap[2048];
	c7_key_eip=eip; c7_key_cs=cs; c7_key_flags=fl;
	c7_diag(snap);
	if(stop) covox_emergency_stop();
	printk("C7D emergency snapshot (stop=%d):\n%s",stop,snap);
}

static const char *pstate[] = {
	"?",
	"R",
	"S",
	"Z",
	"T",
	"D"
};

static void memory(void)
{
	char buf[PAGE_SIZE];

	data_proc_meminfo(buf, 0);
	printk("%s", buf);
	printk("\n");
	data_proc_buddyinfo(buf, 0);
	printk("%s", buf);
	printk("\n");
}

static void proc_list(void)
{
	struct proc *p;

	printk("USER   PID   PPID    RSS S SLEEP_ADDR CMD\n");
	FOR_EACH_PROCESS(p) {
		printk("%d    %5d  %5d  %5d %s ",
			p->uid,
			p->pid,
			p->ppid ? p->ppid->pid : 0,
			p->rss << 2,
			pstate[p->state]);
		if(p->state == PROC_SLEEPING) {
			printk("0x%08x ", p->sleep_address);
		} else {
			printk("           ");
		}
		printk("%s\n", p->argv0);
		p = p->next;
	}

	printk("List of PIDs in running queue: ");
	FOR_EACH_PROCESS_RUNNING(p) {
		printk("%d ", p->pid);
		p = p->next_run;
	}
	printk("\n");
}

void sysrq(int op)
{
	switch(op) {
		case SYSRQ_STACK:
			printk("sysrq: Stack backtrace.\n");
			stack_backtrace();
			break;
		case SYSRQ_MEMORY:
			printk("sysrq: Memory information.\n");
			memory();
			break;
		case SYSRQ_TASKS:
			printk("sysrq: Task list.\n");
			proc_list();
			break;
		case SYSRQ_UNDEF:
			printk("sysrq: Undefined operation.\n");
			break;
	}
}
