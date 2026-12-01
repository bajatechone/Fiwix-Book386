/* Optional Fiwix software-FPU context for its existing per-signal frames.
 * No userspace ABI change. Same-signal recursive and nonlocal returns are
 * limited by Fiwix's existing signal frame design. Distributed under the
 * Fiwix License. */
#ifndef _FIWIX_MATH387_SIGNAL_H
#define _FIWIX_MATH387_SIGNAL_H
#include <fiwix/math387-state.h>
static __inline__ void math387_signal_save(struct math387_state *live,
    struct math387_state *saved,unsigned int *valid,unsigned int sig)
{
    unsigned int bit=1U<<(sig-1);
    saved[sig-1]=*live; *valid|=bit;
    /* Fresh environment in the handler, including no pending exception.
     * Register initialization is lazy on the next x87 instruction. */
    live->initialized=0;
}
static __inline__ int math387_signal_restore(struct math387_state *live,
    struct math387_state *saved,unsigned int *valid,unsigned int sig)
{
    unsigned int bit;
    if(sig<1||sig>=32)return 0;
    bit=1U<<(sig-1);if(!(*valid&bit))return 0;
    *live=saved[sig-1];*valid&=~bit;return 1;
}
#endif
