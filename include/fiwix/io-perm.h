/* Fiwix License. Sparse, private I/O permission storage; 1 bit = deny.
 * The shared hardware TSS is updated with interrupts disabled. */
#ifndef _PERF_IO_PERM_H
#define _PERF_IO_PERM_H
#define IO_MAP_PAGES 2
#define IO_MAP_BYTES 4096U
#define IO_PORTS (IO_BITMAP_SIZE * 8U)
static __inline__ int perf_io_update(unsigned char **map, unsigned int from,
                                    unsigned int num, int allow)
{
    unsigned char *fresh[IO_MAP_PAGES] = { NULL, NULL };
    unsigned int n, j, first, last;
    if(from > IO_PORTS || num > IO_PORTS - from) return -EINVAL;
    if(!num) return 0;
    first = (from >> 3) / IO_MAP_BYTES;
    last = ((from + num - 1) >> 3) / IO_MAP_BYTES;
    /* Allocate everything before modifying permissions, so ENOMEM is atomic. */
    if(allow) {
        for(j = first; j <= last; j++) {
            if(!map[j]) {
                fresh[j] = (unsigned char *)kmalloc(IO_MAP_BYTES);
                if(!fresh[j]) {
                    for(n = 0; n < IO_MAP_PAGES; n++)
                        if(fresh[n]) kfree((unsigned int)fresh[n]);
                    return -ENOMEM;
                }
                memset_l(fresh[j], ~0U, IO_MAP_BYTES / 4);
            }
        }
        for(j = first; j <= last; j++) if(fresh[j]) map[j] = fresh[j];
    }
    for(n = from; n < from + num; n++) {
        unsigned int off = n >> 3;
        unsigned char *p = map[off / IO_MAP_BYTES];
        unsigned char mask = (unsigned char)(1U << (n & 7));
        if(p) {
            if(allow) p[off % IO_MAP_BYTES] &= (unsigned char)~mask;
            else p[off % IO_MAP_BYTES] |= mask;
        }
    }
    /* Keep already allocated maps until process teardown. No allocator call
     * after revocation, and no overhead scanning a page on every ioperm. */
    return 0;
}
static __inline__ void perf_io_load(struct i386_hw_tss *hw, unsigned char *const *map, int *deny_all)
{
    unsigned int j;
    if(!map[0] && !map[1]) {
        /* Use an actual all-deny bitmap instead of an out-of-limit offset.
         * Cache the deny-all state independently of the copied TSS header. */
        if(!*deny_all) {
            memset_l(hw->io_bitmap, ~0U, IO_BITMAP_SIZE / 4);
            hw->io_bitmap[IO_BITMAP_SIZE] = 0xff;
            *deny_all = 1;
        }
        hw->state.io_bitmap_addr = sizeof(struct i386tss);
        return;
    }
    *deny_all = 0;
    for(j = 0; j < IO_MAP_PAGES; j++) {
        if(map[j]) memcpy_l(hw->io_bitmap + j * IO_MAP_BYTES, map[j], IO_MAP_BYTES / 4);
        else memset_l(hw->io_bitmap + j * IO_MAP_BYTES, ~0U, IO_MAP_BYTES / 4);
    }
    hw->io_bitmap[IO_BITMAP_SIZE] = 0xff;
    hw->state.io_bitmap_addr = sizeof(struct i386tss);
}
#endif
