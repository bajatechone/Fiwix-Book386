/* Test real extracted wait functions under a mocked single CPU IRQ model. */
#include <assert.h>
#include <stdio.h>
#define PROC_UNINTERRUPTIBLE 1
#define PROC_INTERRUPTIBLE 2
#define PAGE_LOCKED 1
static unsigned iflag=1, sleeps, irq_seen;
#define SAVE_FLAGS(f) ((f)=iflag)
#define CLI() (iflag=0)
#define RESTORE_FLAGS(f) (iflag=(f))
struct resource {int locked,wanted;};
struct page {unsigned flags;};
static struct {unsigned timeout;} task;
#define current (&task)
static struct resource *resource_wait;
static struct page *page_wait;
static void wakeup(void *p){(void)p;}
static int sleep(void *p,int state){assert(!iflag);assert(state==PROC_INTERRUPTIBLE||state==PROC_UNINTERRUPTIBLE);sleeps++;if(p==resource_wait)resource_wait->locked=0;else if(p==page_wait)page_wait->flags=0;else assert(0);return 0;}
#include "waits.inc"
int main(void){struct resource r={1,0};struct page p={1};resource_wait=&r;page_wait=&p;
 lock_resource(&r);assert(r.locked&&iflag&&sleeps==1);
 r.locked=1;assert(!lock_resource_timeout(&r,10)&&r.locked&&iflag&&sleeps==2&&!task.timeout);
 page_lock(&p);assert((p.flags&PAGE_LOCKED)&&iflag&&sleeps==3);
 iflag=0;r.locked=1;lock_resource(&r);assert(!iflag&&sleeps==4);
 puts("PASS: real resource and page waits enter sleep with IF masked and preserve caller IF");return 0;}
