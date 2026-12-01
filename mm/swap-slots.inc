/* 64 MiB backing area; header and the three validated probe blocks are
 * reserved permanently. One byte per slot, allocated only when enabled.
 * All mutations are serialized by caller's IRQ exclusion on UP i386. */
#define PERF_SWAP_SLOTS 16384U
#define PERF_SWAP_USABLE (PERF_SWAP_SLOTS-4U)
static unsigned char *swap_refs[4];
static unsigned int swap_hint=2, swap_used;
static unsigned char *swap_ref(unsigned int s)
{
    if(s>=PERF_SWAP_SLOTS || s==0 || s==1 || s==8192 || s==16383 || !swap_refs[s>>12]) return 0;
    return &swap_refs[s>>12][s&4095U];
}
static unsigned int swap_take(void)
{
    unsigned int s,n; unsigned char *r;
    if(swap_used>=PERF_SWAP_USABLE) return 0;
    for(n=0;n<PERF_SWAP_SLOTS;n++) {
        s=swap_hint; swap_hint=(s+1)&(PERF_SWAP_SLOTS-1);
        r=swap_ref(s);
        if(r && !*r) { *r=1; swap_used++; return s; }
    }
    return 0;
}
static int swap_hold(unsigned int s)
{
    unsigned char *r=swap_ref(s);
    if(!r || !*r || *r==255) return -1;
    ++*r; return 0;
}
static int swap_drop(unsigned int s)
{
    unsigned char *r=swap_ref(s);
    if(!r || !*r) return -1;
    if(!--*r) {
        /* At high occupancy, reuse a known hole rather than scan 16K slots. */
        if(swap_used >= (PERF_SWAP_USABLE*3U)/4U) swap_hint=s;
        swap_used--;
    }
    return 0;
}
