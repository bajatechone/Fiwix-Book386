/* C7H: restricted audio IRQ window for pinned ATA read buffers.
 * IF is clear on entry; IRQ0 in PLAY is a leaf inside the window, even
 * when a logical scheduler tick becomes due. No generic nested IRQ path.
 * Preserve all PIC masks and IF; never open for ARM, TAIL, idle or generic RTC. */
static unsigned int covox_pio_opt_in, covox_pio_windows, covox_pio_irqs;
static unsigned int covox_pio_irq_before;
unsigned int covox_pio_pit_active, covox_pit_deferred_entries;
unsigned int covox_pio_begin(void)
{
    unsigned int flags, master, slave, pit;
    if(!covox_pio_opt_in || covox_pio_pit_active) return 0;
    pit = covox_pit_state == COVOX_PIT_PLAY;
    if(!pit && !covox_fast_active) return 0;
    SAVE_FLAGS(flags);
    if(flags & 0x200U) return 0;
    master = inport_b(PIC_MASTER + DATA);
    slave = inport_b(PIC_SLAVE + DATA);
    if(pit) {
        if(master & 1U) return 0;
        /* Close cascade and every other master IRQ before opening IF. */
        outport_b(PIC_MASTER + DATA, 0xfe);
        outport_b(PIC_SLAVE + DATA, 0xff);
        covox_pio_irq_before = covox_pit_irqs;
        covox_pio_pit_active = 1;
    } else {
        if((master & (1U << CASCADE_IRQ)) || (slave & 1U)) return 0;
        outport_b(PIC_MASTER + DATA, 0xffU & ~(1U << CASCADE_IRQ));
        outport_b(PIC_SLAVE + DATA, 0xfe);
        covox_pio_irq_before = covox_interrupt.ticks;
    }
    if(covox_pio_windows < 0x7fffffffU) covox_pio_windows++;
    STI();
    return 0x10000U | (master << 8) | slave;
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
    outport_b(PIC_SLAVE + DATA, cookie & 0xffU);
    outport_b(PIC_MASTER + DATA, (cookie >> 8) & 0xffU);
}
