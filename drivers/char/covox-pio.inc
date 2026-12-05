/* C7H: restricted audio IRQ window for pinned ATA read buffers.
 * IF is clear on entry; IRQ0 in PLAY is a leaf inside the window, even
 * when a logical scheduler tick becomes due. No generic nested IRQ path.
 * Preserve all PIC masks and IF; never open for ARM, TAIL, idle or generic RTC. */
unsigned int covox_pio_opt_in, covox_pio_trace;
static unsigned int covox_pio_windows, covox_pio_irqs;
static unsigned int covox_pio_irq_before;
static unsigned int covox_pio_ext_windows, covox_pio_ext_irqs;
static unsigned int covox_pio_taskfile_windows;
static struct {
    unsigned int attempts, sampled, pending_before, newly_pending;
} covox_pio_probes[2];

#define COVOX_PIO_COOKIE_TASKFILE 0x80000U

unsigned int covox_pio_pit_active, covox_pit_deferred_entries;
static unsigned int covox_pio_begin_kind(unsigned int extended)
{
    unsigned int flags, master, slave = 0, pit, cookie = 0;
    if(!covox_pio_opt_in || covox_pio_pit_active || (extended && covox_pio_opt_in < 2)) return 0;
    pit = covox_pit_state == COVOX_PIT_PLAY;
    if(!pit && (!covox_fast_active || covox_pio_opt_in == COVOX_PIO_COMPACT)) return 0;
    SAVE_FLAGS(flags);
    if(flags & 0x200U) return 0;
    master = pic_master_mask;
    /* Master cascade is closed for PIT; expanded mode leaves slave mask intact. */
    if(pit && covox_pio_opt_in >= 2) cookie |= 0x40000U;
    else slave = pic_slave_mask;
    if(pit) {
        if(master & 1U) return 0;
        /* Close cascade and every other master IRQ before opening IF. */
        pic_write_mask(PIC_MASTER, 0xfe);
        if(!(cookie & 0x40000U)) pic_write_mask(PIC_SLAVE, 0xff);
        covox_pio_irq_before = covox_pit_irqs;
        covox_pio_pit_active = 1;
    } else {
        if((master & (1U << CASCADE_IRQ)) || (slave & 1U)) return 0;
        pic_write_mask(PIC_MASTER, 0xffU & ~(1U << CASCADE_IRQ));
        pic_write_mask(PIC_SLAVE, 0xfe);
        covox_pio_irq_before = covox_interrupt.ticks;
    }
    if(covox_pio_windows < 0x7fffffffU) covox_pio_windows++;
    if(extended) {
        cookie |= 0x20000U;
        if(covox_pio_ext_windows < 0x7fffffffU) covox_pio_ext_windows++;
    }
    STI();
    return cookie | 0x10000U | (master << 8) | slave;
}
int covox_pio_expanded_playing(void)
{
    return covox_pio_opt_in >= 2 &&
           (covox_pit_state == COVOX_PIT_PLAY ||
            (covox_pio_opt_in == 2 && covox_fast_active));
}
unsigned int covox_pio_begin(void) { return covox_pio_begin_kind(0); }
unsigned int covox_pio_begin_extended(void) { return covox_pio_begin_kind(1); }
unsigned int covox_pio_begin_taskfile(void)
{
    unsigned int cookie;
    if(covox_pio_opt_in != COVOX_PIO_COMPACT) return 0;
    cookie = covox_pio_begin_extended();
    return cookie ? cookie | COVOX_PIO_COOKIE_TASKFILE : 0;
}

void covox_pio_end(unsigned int cookie)
{
    unsigned int delta;
    if(!cookie) return;
    CLI();
    delta = (covox_pio_pit_active ? covox_pit_irqs : covox_interrupt.ticks) - covox_pio_irq_before;
    covox_pio_pit_active = 0;
    if(delta > 0x7fffffffU - covox_pio_irqs) covox_pio_irqs = 0x7fffffffU;
    else covox_pio_irqs += delta;
    if(cookie & 0x20000U) {
        if(delta > 0x7fffffffU - covox_pio_ext_irqs) covox_pio_ext_irqs = 0x7fffffffU;
        else covox_pio_ext_irqs += delta;
    }
    if((cookie & COVOX_PIO_COOKIE_TASKFILE) && covox_pio_taskfile_windows < 0x7fffffffU)
        covox_pio_taskfile_windows++;
    if(!(cookie & 0x40000U)) pic_write_mask(PIC_SLAVE, cookie & 0xffU);
    pic_write_mask(PIC_MASTER, (cookie >> 8) & 0xffU);
}

/* Take two non-acknowledging IRR snapshots in 1 out of 32 masked spans.
 * This shows where IRQ0 became pending, with no clock reprogramming. The
 * single IRR bit cannot distinguish multiple edges or measure elapsed time. */
static unsigned int covox_pio_irq_pending(void)
{
    outport_b(PIC_MASTER, PIC_READ_IRR);
    return inport_b(PIC_MASTER) & 1U;
}

unsigned int covox_pio_probe_begin(unsigned int section)
{
    unsigned int flags;
    if(!covox_pio_trace || covox_pit_state != COVOX_PIT_PLAY) return 0;
    SAVE_FLAGS(flags);
    if((flags & 0x200U) || (++covox_pio_probes[section].attempts & 31U)) return 0;
    return 2U | covox_pio_irq_pending();
}

void covox_pio_probe_end(unsigned int section, unsigned int cookie)
{
    unsigned int pending;
    if(!cookie) return;
    pending = covox_pio_irq_pending();
    covox_pio_probes[section].sampled++;
    covox_pio_probes[section].pending_before += cookie & 1U;
    covox_pio_probes[section].newly_pending += pending & ~cookie;
}

static void covox_pio_reset_probes(void)
{
    unsigned int i;
    covox_pio_taskfile_windows = 0;
    for(i = 0; i < sizeof(covox_pio_probes) / sizeof(covox_pio_probes[0]); i++) {
        covox_pio_probes[i].attempts = 0;
        covox_pio_probes[i].sampled = 0;
        covox_pio_probes[i].pending_before = 0;
        covox_pio_probes[i].newly_pending = 0;
    }
}
