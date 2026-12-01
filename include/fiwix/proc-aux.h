/* Fiwix License: per-live-process ordinary descriptor and signal storage. */
#ifndef _FIWIX_PROC_AUX_H
#define _FIWIX_PROC_AUX_H
#include <fiwix/math-aux.h>
static __inline__ void proc_aux_bind(struct proc *p, struct proc_aux *a)
{
    p->aux = a;
    p->fd = a->fd;
    p->fd_flags = a->fd_flags;
    p->sc = a->sc;
}
static __inline__ struct proc_aux *proc_aux_new(void)
{
    struct proc_aux *a;
    /* kmalloc supports at most one page. Check at compile time. */
    typedef char fits_in_page[(sizeof(struct proc_aux) <= PAGE_SIZE) ? 1 : -1];
    (void)sizeof(fits_in_page);
    a = (struct proc_aux *)kmalloc(sizeof(*a));
    if(a) memset_b(a, 0, sizeof(*a));
    return a;
}
static __inline__ void proc_aux_clone(struct proc *child, const struct proc *parent)
{
    struct proc_aux *a = child->aux;
#if defined(CONFIG_MATH_EMULATION) && defined(CONFIG_MATH_SIGNAL_CONTEXT)
    struct math387_state *math_aux = child->math387_signal;
#endif
    /* proc_slot_init() immediately initializes the whole TSS and I/O bitmap.
     * The original fork copied that 8 KiB bitmap only to overwrite it. */
    memcpy_b((char *)child + sizeof(child->tss),
             (const char *)parent + sizeof(parent->tss),
             sizeof(*child) - sizeof(child->tss));
    child->io_perm[0] = child->io_perm[1] = NULL;
    proc_aux_bind(child, a);
#if defined(CONFIG_MATH_EMULATION) && defined(CONFIG_MATH_SIGNAL_CONTEXT)
    perf_math_clone(child, parent, math_aux);
#endif
    memcpy_b(a, parent->aux, sizeof(*a));
}
#endif
