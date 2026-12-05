#ifndef _FIWIX_COVOX_H
#define _FIWIX_COVOX_H
/* Experimental local ABI; not OSS. Scalar ioctl arguments/results. */
#define COVOX_MAJOR 241
#define COVOX_MINOR 0
#define COVOX_PORT 0x278
#define COVOX_CAPACITY 16384
#define COVOX_CHUNK 4096
#define COVOX_WATERMARK 8192
/* Offsets used by the dedicated IRQ8 entry. Checked against C layout. */
#define COVOX_HEAD (COVOX_CAPACITY)
#define COVOX_TAIL (COVOX_CAPACITY + 4)
#define COVOX_UNDERRUN_OFF (COVOX_CAPACITY + 8)
#define COVOX_RUNNING_OFF (COVOX_CAPACITY + 12)
#define COVOX_EOF_OFF (COVOX_CAPACITY + 16)
#define COVOX_KSTAT_IRQS_OFF 16
#define COVOX_RATE 0x4301
#define COVOX_START 0x4302
#define COVOX_STOP 0x4303
#define COVOX_QUEUED 0x4304
#define COVOX_PLAYED 0x4305
#define COVOX_UNDERRUN 0x4306
#define COVOX_RUNNING 0x4307
#define COVOX_END 0x4308
#define COVOX_WAIT 0x4309
#define COVOX_DRAIN 0x430a
#define COVOX_FAST 0x430b
#define COVOX_ELAPSED 0x430c
#define COVOX_IRQS 0x430d
/* Optional timing instrumentation; PIT remains at 100 Hz. */
#define COVOX_TRACE 0x430e
#define COVOX_GAPS 0x430f
#define COVOX_MIN_GAP 0x4310
#define COVOX_MAX_GAP 0x4311
#define COVOX_LATE_GAPS 0x4312
#define COVOX_SHORT_GAPS 0x4313
#define COVOX_PIT_PERIOD 11931
/* Optional experimental IRQ0 sample clock. RTC remains the default. */
#define COVOX_CLOCK 0x4314
#define COVOX_DIVISOR 0x4315
/* C7B: 0=normal, 1=sample clock stalled, 2=producer starved. */
#define COVOX_FAULT 0x4316
/* C7H experimental RTC/PIT PIO read windows, opt-in per open. */
#define COVOX_PIO_WINDOW 0x4317
#define COVOX_PIO_WINDOWS 0x4318
#define COVOX_PIO_IRQS 0x4319
#define COVOX_PIT_DEFERRED 0x431a
#define COVOX_PIO_EXT_WINDOWS 0x431b
#define COVOX_PIO_EXT_IRQS 0x431c
#define COVOX_PIO_TRACE 0x431d
#define COVOX_PIO_COMPACT 3
#define COVOX_PIO_PROBE_TASKFILE 0
#define COVOX_PIO_PROBE_TIMEOUT 1
#define COVOX_FAULT_CLOCK 1
#define COVOX_FAULT_STARVED 2
#define COVOX_FAULT_EMERGENCY 3
#define COVOX_PIT_IDLE 0
#define COVOX_PIT_PLAY 1
#define COVOX_PIT_TAIL 2
#define COVOX_PIT_ARM 3
#ifndef ASM_FILE
extern unsigned int covox_pit_state, covox_pit_phase, covox_pit_divisor;
extern unsigned int covox_pio_opt_in, covox_pio_trace;
int covox_pio_expanded_playing(void);
unsigned int covox_pio_begin(void);
unsigned int covox_pio_begin_extended(void);
unsigned int covox_pio_begin_taskfile(void);
void covox_pio_end(unsigned int);
unsigned int covox_pio_probe_begin(unsigned int);
void covox_pio_probe_end(unsigned int, unsigned int);
void covox_init(void);
void covox_timer_tick(void);
void covox_emergency_stop(void);
int covox_diag(char *);
#endif
#endif
