/* Native Book386 Covox PCM. Distributed under the Fiwix License. */
#include <fiwix/asm.h>
#include <fiwix/devices.h>
#include <fiwix/fs.h>
#include <fiwix/fd.h>
#include <fiwix/fcntl.h>
#include <fiwix/process.h>
#include <fiwix/errno.h>
#include <fiwix/stdio.h>
#include <fiwix/cmos.h>
#include <fiwix/irq.h>
#include <fiwix/pic.h>
#include <fiwix/covox.h>
#include <fiwix/kernel.h>
#include <fiwix/string.h>
#include <fiwix/sleep.h>
#include <fiwix/sched.h>
#include <fiwix/timer.h>
#include <fiwix/pit.h>

/* Bulk copies use the existing audited i386 REP MOVS routines. */
#ifndef COVOX_COPY
static void covox_bulkcopy(void *dest, const void *src, unsigned int n)
{
	if(n >> 2) memcpy_l(dest, src, n >> 2);
	if(n & 3) memcpy_b((unsigned char *)dest + (n & ~3U), (const unsigned char *)src + (n & ~3U), n & 3);
}
#define COVOX_COPY covox_bulkcopy
#endif
#include "covox-core.inc"

#if COVOX_PIT_PERIOD != (OSCIL / HZ)
#error Covox phase probe requires the standard PIT divisor
#endif
#define RTC_IRQ 8
#define RTC_PF 0x40
#define RTC_IRQ_BITS (CMOS_STATB_PIE | CMOS_STATB_AIE | CMOS_STATB_UIE)
struct covox_stream covox_pcm;
#define pcm covox_pcm
unsigned int covox_fast_active;
unsigned int covox_pit_state, covox_pit_phase, covox_pit_divisor, covox_pit_irqs;
static unsigned int pit_mode;
/* Only touched under IF=0. Trace is opt-in because latching PIT costs I/O. */
unsigned int covox_trace, covox_prev_count, covox_gap_count;
unsigned int covox_min_gap, covox_max_gap, covox_late_gaps, covox_short_gaps;
unsigned int covox_late_limit, covox_short_limit;
static void reset_trace(void)
{
 covox_prev_count = ~0U;
 covox_gap_count = covox_max_gap = covox_late_gaps = covox_short_gaps = 0;
 covox_min_gap = COVOX_PIT_PERIOD;
}
static unsigned int fast_mode = 1, writer_busy, wait_space, wait_drain, start_ticks;
static char space_event, drain_event;
/* Checked at logical 100 Hz, never in the sample IRQ. */
static unsigned int watchdog_tail, watchdog_tick, stream_fault;
/* Assembly relies only on these verified offsets, not compiler layout guesses. */
#define OFFSET_CHECK(field, off) typedef char covox_offset_##field[__builtin_offsetof(struct covox_stream, field) == (off) ? 1 : -1]
OFFSET_CHECK(head, COVOX_HEAD);
OFFSET_CHECK(tail, COVOX_TAIL);
OFFSET_CHECK(underrun, COVOX_UNDERRUN_OFF);
OFFSET_CHECK(running, COVOX_RUNNING_OFF);
OFFSET_CHECK(eof, COVOX_EOF_OFF);
static struct fd *owner;
static unsigned int rate = 4096;
static unsigned char saved_a, saved_b;

/* No user pointers, allocation, sleeping or scheduler changes in IRQ8. */
static void covox_irq(int irq, struct sigcontext *sc)
{
	int sample;
	if(!(cmos_read(CMOS_STATC) & RTC_PF)) return;
	sample = covox_sample(&pcm);
	if(sample >= 0) outport_b(COVOX_PORT, sample);
}
struct interrupt covox_interrupt = {0, "covox-rtc", covox_irq, 0};
#include "covox-pio.inc"

typedef char covox_irq_ticks_offset[__builtin_offsetof(struct interrupt, ticks) == 0 ? 1 : -1];
typedef char covox_kstat_offset[__builtin_offsetof(struct kernel_stat, irqs) == COVOX_KSTAT_IRQS_OFF ? 1 : -1];

/* All start/stop calls run with IF clear, including CMOS register changes. */
static int start_pcm(void)
{
	int code;
	if(pcm.running) return -EBUSY;
	if(stream_fault) return -EIO;
	/* C4 guest rebooted with generic IRQ8 plus tracing. Fail closed. */
	if(covox_trace && !fast_mode) return -EINVAL;
	if(!covox_used(&pcm)) return -EINVAL;
 if(pit_mode) {
  if(!fast_mode || covox_trace || !covox_pit_rate(rate)) return -EINVAL;
  if(covox_pit_state != COVOX_PIT_IDLE) return -EBUSY;
  /* Arm at the next existing 100 Hz edge: do not cut a scheduler tick. */
  outport_b(COVOX_PORT, 128);
  pcm.running = 1;
  covox_pit_phase = covox_pit_irqs = 0;
  covox_pio_windows = covox_pio_irqs = covox_pit_deferred_entries = 0;
    covox_pio_ext_windows = covox_pio_ext_irqs = 0;
  covox_pio_reset_probes();
  covox_pit_divisor = covox_pit_rate(rate);
  start_ticks = CURRENT_TICKS;
  watchdog_tick = start_ticks; watchdog_tail = pcm.tail;
  covox_pit_state = COVOX_PIT_ARM;
  return 0;
 }
 if(covox_trace && covox_pit_state != COVOX_PIT_IDLE) return -EBUSY;
	if(irq_table[RTC_IRQ] != &covox_interrupt || covox_interrupt.next) return -EBUSY;
	code = covox_rtc_rate(rate);
	if(code < 0) return -EINVAL;
	saved_a = cmos_read(CMOS_STATA) & 0x7f;
	saved_b = cmos_read(CMOS_STATB);
	if(saved_b & (RTC_IRQ_BITS | CMOS_STATB_SET)) return -EBUSY;
	/* Standard 32.768 kHz RTC divider; do not touch nonstandard modes. */
	if((saved_a & 0x70) != 0x20) return -ENODEV;
	disable_irq(RTC_IRQ);
	cmos_write(CMOS_STATA, (saved_a & 0x70) | code);
	(void)cmos_read(CMOS_STATC);
	outport_b(COVOX_PORT, 128);
	pcm.running = 1;
	covox_interrupt.ticks = 0;
    covox_pio_windows = covox_pio_irqs = covox_pit_deferred_entries = 0;
    covox_pio_ext_windows = covox_pio_ext_irqs = 0;
    reset_trace();
    covox_late_limit = (OSCIL * 3U / 2) / rate;
    covox_short_limit = OSCIL / (2 * rate);
	start_ticks = CURRENT_TICKS;
  watchdog_tick = start_ticks; watchdog_tail = pcm.tail;
	covox_fast_active = fast_mode;
	cmos_write(CMOS_STATB, saved_b | CMOS_STATB_PIE);
	enable_irq(RTC_IRQ);
	return 0;
}
static void stop_pcm(void)
{
	if(pcm.running && pit_mode) {
		/* Stop DAC writes now; restore PIT at the next logical timer edge. */
		if(covox_pit_state == COVOX_PIT_ARM) covox_pit_state = COVOX_PIT_IDLE;
		else if(covox_pit_state == COVOX_PIT_PLAY) covox_pit_state = COVOX_PIT_TAIL;
		outport_b(COVOX_PORT, 128);
	} else if(pcm.running) {
		disable_irq(RTC_IRQ);
		covox_fast_active = 0;
		cmos_write(CMOS_STATB, saved_b);
		cmos_write(CMOS_STATA, saved_a);
		(void)cmos_read(CMOS_STATC);
		outport_b(COVOX_PORT, 128);
	}
	/* Discard any unplayed samples but retain diagnostic counters. */
	pcm.running = pcm.eof = 0;
	pcm.head = pcm.tail;
	if(wait_space) wakeup(&space_event);
	if(wait_drain) wakeup(&drain_event);
}
void covox_emergency_stop(void)
{
	unsigned int flags;
	SAVE_FLAGS(flags); CLI();
	if(owner) { stream_fault = COVOX_FAULT_EMERGENCY; stop_pcm(); }
	RESTORE_FLAGS(flags);
}

#ifdef __KERNEL__
int covox_diag(char *b)
{
	int n;
	n = sprintk(b, "Covox owner=%x rate=%u pit=%u running=%u head=%u tail=%u under=%u fault=%u writer=%u wait=%u/%u\n",
		(unsigned int)owner, rate, covox_pit_state, pcm.running, pcm.head, pcm.tail, pcm.underrun, stream_fault, writer_busy, wait_space, wait_drain);
	n += sprintk(b + n, "Covox ATA taskfile_windows=%u trace=%u masked_taskfile=%u/%u/%u timeout_arm=%u/%u/%u\n",
		covox_pio_taskfile_windows, covox_pio_trace,
		covox_pio_probes[COVOX_PIO_PROBE_TASKFILE].sampled,
		covox_pio_probes[COVOX_PIO_PROBE_TASKFILE].pending_before,
		covox_pio_probes[COVOX_PIO_PROBE_TASKFILE].newly_pending,
		covox_pio_probes[COVOX_PIO_PROBE_TIMEOUT].sampled,
		covox_pio_probes[COVOX_PIO_PROBE_TIMEOUT].pending_before,
		covox_pio_probes[COVOX_PIO_PROBE_TIMEOUT].newly_pending);
	return n;
}
#endif

static int covox_acquire(struct fd *f)
{
	unsigned int flags;
	SAVE_FLAGS(flags); CLI();
	if(owner) { RESTORE_FLAGS(flags); return -EBUSY; }
	owner = f;
	covox_clear(&pcm);
	rate = 4096;
	fast_mode = 1;
    pit_mode = 0;
    covox_trace = 0;
    reset_trace();
	writer_busy = stream_fault = 0;
    covox_pio_opt_in = covox_pio_windows = covox_pio_irqs = covox_pit_deferred_entries = 0;
    covox_pio_ext_windows = covox_pio_ext_irqs = 0;
    covox_pio_trace = 0;
    covox_pio_reset_probes();
	RESTORE_FLAGS(flags);
	return 0;
}
static int covox_open(struct inode *i, struct fd *f)
{
	if(MINOR(i->rdev) != COVOX_MINOR) return -ENXIO;
	if(!IS_SUPERUSER) return -EPERM;
	if((f->flags & O_ACCMODE) == O_RDONLY) return -EINVAL;
	return covox_acquire(f);
}
static int covox_close(struct inode *i, struct fd *f)
{
	unsigned int flags;
	SAVE_FLAGS(flags); CLI();
	if(owner != f) { RESTORE_FLAGS(flags); return -EBADF; }
	stop_pcm();
	owner = 0;
	RESTORE_FLAGS(flags);
	return 0;
}
static int covox_write(struct inode *i, struct fd *f, const char *buffer, __size_t count)
{
	unsigned int flags, n, head;
	if(!count) return 0;
	if(count > COVOX_CHUNK) count = COVOX_CHUNK;
	SAVE_FLAGS(flags); CLI();
	if(owner != f) { RESTORE_FLAGS(flags); return -EBADF; }
	if(stream_fault) { RESTORE_FLAGS(flags); return -EIO; }
	if(pcm.eof) { RESTORE_FLAGS(flags); return -EINVAL; }
	/* Keep scalar ioctl results nonnegative; reopen for streams above 2 GiB. */
	if(count > 0x7fffffffU - pcm.head) { RESTORE_FLAGS(flags); return -EFBIG; }
	/* Avoid a one-byte-at-a-time refill loop: at high rates the IRQ
	 * can free another byte before every write syscall completes. Once
	 * streaming, accept a whole bounded chunk or tell the writer to wait. */
	if(writer_busy || !(n = covox_reserve(&pcm, count)) || (pcm.running && n < count)) {
		RESTORE_FLAGS(flags); return -EAGAIN;
	}
	writer_busy = 1;
	head = pcm.head;
	RESTORE_FLAGS(flags);
	/* No unpublished byte is visible to IRQ8. A user page fault is safe
	 * here; no other writer or destructive ioctl may alter the reservation. */
	covox_copy(&pcm, head, (const unsigned char *)buffer, n);
	SAVE_FLAGS(flags); CLI();
	if(stream_fault) { writer_busy = 0; RESTORE_FLAGS(flags); return -EIO; }
	covox_publish(&pcm, n);
	writer_busy = 0;
	RESTORE_FLAGS(flags);
	return n;
}

#ifdef __KERNEL__
static void oss_prime(void);
#endif
/* Wake at normal PIT frequency, never on the audio IRQ hot path. */
void covox_timer_tick(void)
{
	unsigned int flags;
#ifdef __KERNEL__
	oss_prime();
#endif
	if(!pcm.running && !wait_space && !wait_drain) return;
	SAVE_FLAGS(flags); CLI();
	if(pcm.running) {
		if(pcm.tail != watchdog_tail) {
			watchdog_tail = pcm.tail;
			watchdog_tick = CURRENT_TICKS;
		} else if((!pcm.eof || covox_used(&pcm)) && !writer_busy &&
		          CURRENT_TICKS - watchdog_tick >= 2U * HZ) {
			stream_fault = covox_used(&pcm) ? COVOX_FAULT_CLOCK : COVOX_FAULT_STARVED;
			stop_pcm();
		}
	}
	if(wait_space && (!pcm.running || covox_used(&pcm) <= COVOX_WATERMARK)) wakeup(&space_event);
	if(wait_drain && (!pcm.running || !covox_used(&pcm))) wakeup(&drain_event);
	RESTORE_FLAGS(flags);
}

/* Called with IF clear; sleep() atomically enqueues and re-enables IRQs
 * via scheduler. Finite watchdog: no endless wait if RTC stops. */
static int wait_pcm(struct fd *f, int drain)
{
	unsigned int last = pcm.tail, stalls = 0;
	unsigned int *waiters = drain ? &wait_drain : &wait_space;
	void *event = drain ? (void *)&drain_event : (void *)&space_event;
	int sig;
	while(owner == f && pcm.running) {
		if(drain ? !covox_used(&pcm) : covox_used(&pcm) <= COVOX_WATERMARK) return 0;
		current->timeout = HZ;
		++*waiters;
		sig = sleep(event, PROC_INTERRUPTIBLE);
		--*waiters;
		current->timeout = 0;
		if(sig) return -EINTR;
		if(pcm.tail == last) { if(++stalls >= 3) return -EIO; }
		else { last = pcm.tail; stalls = 0; }
	}
	return stream_fault ? -EIO : -EINVAL;
}
static int covox_ioctl(struct inode *i, struct fd *f, int cmd, unsigned int arg)
{
	unsigned int flags;
	int rc = -EINVAL;
	SAVE_FLAGS(flags); CLI();
	if(owner != f) { RESTORE_FLAGS(flags); return -EBADF; }
	if(cmd == COVOX_FAST) {
		if(pcm.running || writer_busy) rc = -EBUSY;
		else if(arg <= 1 && (arg || (!covox_trace && !pit_mode && !covox_pio_opt_in))) { fast_mode = arg; rc = 0; }
	} else if(cmd == COVOX_PIO_WINDOW) {
        if(pcm.running || writer_busy) rc = -EBUSY;
        else if(arg <= COVOX_PIO_COMPACT && (!arg || fast_mode) &&
                (arg != COVOX_PIO_COMPACT || pit_mode)) { covox_pio_opt_in = arg; rc = 0; }
    } else if(cmd == COVOX_PIO_TRACE) {
        if(pcm.running || writer_busy) rc = -EBUSY;
        else if(arg <= 1 && (!arg || (fast_mode && pit_mode))) { covox_pio_trace = arg; rc = 0; }
    } else if(cmd == COVOX_TRACE) {
        if(pcm.running || writer_busy) rc = -EBUSY;
        else if(arg <= 1 && (!arg || (fast_mode && !pit_mode))) { covox_trace = arg; rc = 0; }
    } else if(cmd == COVOX_CLOCK) {
        if(pcm.running || covox_used(&pcm) || writer_busy) rc = -EBUSY;
        else if(arg <= 1 && (arg ? (fast_mode && !covox_trace) :
                (!covox_pio_trace && covox_pio_opt_in != COVOX_PIO_COMPACT))) {
         pit_mode = arg; rate = 4096; rc = 0;
        }
    } else if(cmd == COVOX_RATE) {
		if(pcm.running || covox_used(&pcm) || writer_busy) rc = -EBUSY;
		else if(pit_mode ? covox_pit_rate(arg) != 0 : covox_rtc_rate(arg) >= 0) { rate = arg; rc = rate; }
	} else if(!arg) {
		switch(cmd) {
			case COVOX_START: rc = writer_busy ? -EBUSY : start_pcm(); break;
			case COVOX_STOP: if(writer_busy) rc = -EBUSY; else { stop_pcm(); rc = 0; } break;
			case COVOX_QUEUED: rc = covox_used(&pcm); break;
			case COVOX_PLAYED: rc = pcm.tail; break;
			case COVOX_UNDERRUN: rc = pcm.underrun; break;
			case COVOX_RUNNING: rc = pcm.running; break;
			case COVOX_END: if(writer_busy) rc = -EBUSY; else if(pcm.running) { pcm.eof = 1; rc = 0; } break;
			case COVOX_WAIT: rc = wait_pcm(f, 0); break;
			case COVOX_DRAIN: if(pcm.eof) rc = wait_pcm(f, 1); break;
			case COVOX_ELAPSED: rc = CURRENT_TICKS - start_ticks; break;
			case COVOX_IRQS: rc = pit_mode ? covox_pit_irqs : covox_interrupt.ticks; break;
            case COVOX_DIVISOR: rc = pit_mode ? covox_pit_rate(rate) : 0; break;
            case COVOX_FAULT: rc = stream_fault; break;
            case COVOX_PIO_WINDOWS: rc = covox_pio_windows; break;
            case COVOX_PIO_IRQS: rc = covox_pio_irqs; break;
            case COVOX_PIO_EXT_WINDOWS: rc = covox_pio_ext_windows; break;
            case COVOX_PIO_EXT_IRQS: rc = covox_pio_ext_irqs; break;
            case COVOX_PIT_DEFERRED: rc = covox_pit_deferred_entries > 0x7fffffffU ? 0x7fffffff : covox_pit_deferred_entries; break;
            case COVOX_GAPS: rc = covox_gap_count; break;
            case COVOX_MIN_GAP: rc = covox_gap_count ? covox_min_gap : 0; break;
            case COVOX_MAX_GAP: rc = covox_max_gap; break;
            case COVOX_LATE_GAPS: rc = covox_late_gaps; break;
            case COVOX_SHORT_GAPS: rc = covox_short_gaps; break;
		}
	}
	RESTORE_FLAGS(flags);
	return rc;
}
static struct fs_operations covox_ops = {
	.open = covox_open, .close = covox_close,
	.write = covox_write, .ioctl = covox_ioctl
};
static struct device covox_device = {
	.name = "covox", .major = COVOX_MAJOR,
	.minors = {1}, .ops = &covox_ops
};
#ifdef __KERNEL__
#include "covox-oss.inc"
#endif
void covox_init(void)
{
	unsigned int flags;
	SAVE_FLAGS(flags); CLI();
	if(irq_table[RTC_IRQ] || register_irq(RTC_IRQ, &covox_interrupt)) {
		RESTORE_FLAGS(flags);
		printk("covox: IRQ8 unavailable (optional)\n"); return;
	}
	if(register_device(CHR_DEV, &covox_device)) {
		unregister_irq(RTC_IRQ, &covox_interrupt);
		RESTORE_FLAGS(flags);
		printk("covox: device registration failed\n"); return;
	}
#ifdef __KERNEL__
	if(register_device(CHR_DEV, &oss_device)) printk("covox: OSS device registration failed\n");
#endif
	RESTORE_FLAGS(flags);
	/* Write-only hardware is not detectable. No DAC/RTC writes at boot. */
	printk("covox     0x0278            8       optional PCM (not probed)\n");
}
