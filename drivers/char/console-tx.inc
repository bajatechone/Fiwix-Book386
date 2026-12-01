/* Only called with interrupts masked. Reuse the consumed space of the
 * tail block before declaring the queue full. This does not change its
 * capacity, logical order, count, or ownership. */
static int console_requeue(struct clist *q, unsigned char ch)
{
    struct cblock *cb;
    unsigned int n, used;
    int rc = charq_putchar(q, ch);
    if(rc >= 0) return rc;
    cb = q->tail;
    if(!cb || cb->end_off != CBSIZE || !cb->start_off) return rc;
    used = cb->end_off - cb->start_off;
    for(n = 0; n < used; n++) cb->data[n] = cb->data[cb->start_off + n];
    cb->start_off = 0;
    cb->end_off = used;
    return charq_putchar(q, ch);
}

/* Bounded, ordered console TX fallback. Called only for kernel logging.
 * Never sleeps or allocates directly. Existing queued bytes go first.
 * Caller serializes printk; this helper also preserves interrupt state. */
int serial_console_putc(struct tty *tty, unsigned char ch)
{
    struct serial *s = (struct serial *)tty->driver_data;
    unsigned int flags, budget;
    int rc = -EAGAIN;
    SAVE_FLAGS(flags); CLI();
    if(!s || !(s->flags & UART_ACTIVE) ||
       (inport_b(s->ioaddr + UART_LCR) & UART_LCR_DLAB)) goto out;
    /* Fast path: use the usual interrupt-driven TX queue. */
    if(!console_requeue(&tty->write_q, ch)) {
        serial_write(tty);
        rc = 0;
        goto out;
    }
    /* The queue can have a full tail even if its remaining count is small.
     * Drain it in FIFO order, polling readiness with a finite total budget.
     * If the shared cblock pool is exhausted, send directly after the queue
     * is empty. Do not silently discard queued bytes or reset the FIFO. */
    budget = 262144;
    while(budget--) {
        if(!(inport_b(s->ioaddr + UART_LSR) & UART_LSR_THRE)) continue;
        if(tty->write_q.count) {
            serial_send(tty);
            if(!console_requeue(&tty->write_q, ch)) {
                serial_write(tty);
                rc = 0;
                goto out;
            }
        } else {
            outport_b(s->ioaddr + UART_TD, ch);
            rc = 0;
            goto out;
        }
    }
out:
    RESTORE_FLAGS(flags);
    return rc;
}
