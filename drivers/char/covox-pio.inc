/* C7F: optional RTC-only interrupt window for pinned ATA read buffers.
 * Caller is the ATA PIO completion path, not a generic IRQ dispatcher.
 * IF is initially clear; generic IRQ handler has already acknowledged IDE.
 * Only the leaf assembly IRQ8 is eligible; no scheduler or bottom halves.
 * Leave all other mask bits and IF exactly as found. */
static unsigned int covox_pio_opt_in, covox_pio_windows, covox_pio_irqs;
static unsigned int covox_pio_irq_before;
unsigned int covox_pio_begin(void)
{
    unsigned int flags, master, slave;
    if(!covox_pio_opt_in || !covox_fast_active) return 0;
    SAVE_FLAGS(flags);
    if(flags & 0x200U) return 0; /* IRQs already enabled; do not change masks. */
    master = inport_b(PIC_MASTER + DATA);
    slave = inport_b(PIC_SLAVE + DATA);
    if((master & (1U << CASCADE_IRQ)) || (slave & 1U)) return 0;
    /* Mask first on master; then restrict slave. IF stays clear. */
    outport_b(PIC_MASTER + DATA, 0xffU & ~(1U << CASCADE_IRQ));
    outport_b(PIC_SLAVE + DATA, 0xfe);
    covox_pio_irq_before = covox_interrupt.ticks;
    if(covox_pio_windows < 0x7fffffffU) covox_pio_windows++;
    STI();
    return 0x10000U | (master << 8) | slave;
}
void covox_pio_end(unsigned int cookie)
{
    unsigned int delta;
    if(!cookie) return;
    CLI();
    delta = covox_interrupt.ticks - covox_pio_irq_before;
    if(delta > 0x7fffffffU - covox_pio_irqs) covox_pio_irqs = 0x7fffffffU;
    else covox_pio_irqs += delta;
    outport_b(PIC_SLAVE + DATA, cookie & 0xffU);
    outport_b(PIC_MASTER + DATA, (cookie >> 8) & 0xffU);
}
