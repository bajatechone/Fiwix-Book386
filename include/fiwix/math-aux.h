/* Fiwix License. Reserve all NSIG snapshots when a process is created,
 * rather than reserving them for every empty slot. No allocation during
 * signal delivery. */
#ifndef _PERF_MATH_AUX_H
#define _PERF_MATH_AUX_H
#ifdef CONFIG_MATH_EMULATION
#ifdef CONFIG_MATH_SIGNAL_CONTEXT
#define PERF_MATH_BYTES (NSIG * sizeof(struct math387_state))
static __inline__ struct math387_state *perf_math_new(void)
{
    struct math387_state *p;
    typedef char fits_in_page[(PERF_MATH_BYTES <= PAGE_SIZE) ? 1 : -1];
    (void)sizeof(fits_in_page);
    p = (struct math387_state *)kmalloc(PERF_MATH_BYTES);
    if(p) memset_b(p, 0, PERF_MATH_BYTES);
    return p;
}
static __inline__ void perf_math_clone(struct proc *child,
                                        const struct proc *parent,
                                        struct math387_state *storage)
{
    unsigned int n, valid = parent->math387_signal_valid;
    child->math387_signal = storage;
    /* The signal restore helper never reads invalid entries. The new page
     * was already zeroed, so avoid copying the common all-invalid array. */
    for(n = 0; valid && n < NSIG; n++, valid >>= 1) {
        if(valid & 1U) storage[n] = parent->math387_signal[n];
    }
}
#endif
#endif
#endif
