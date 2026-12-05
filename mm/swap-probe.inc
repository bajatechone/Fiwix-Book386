/* Experimental swap transport validation, NOT active swap. A deliberately
 * provisioned scratch disk is required; never touch root or a mounted FS.
 * No request allocation during I/O: request/descriptor live on kernel stack,
 * the payload is a single separately allocated physical page. */
#define PERF_SWAP_DEV MKDEV(3, 65)
#define PERF_SWAP_KIB 65536U
#define PERF_SWAP_MAGIC "FIWIX-SWAP-PAGING-V042-64M-9d86b8e1"
int perf_swap_probe_status; /* 0 absent, 1 passed, -1 error, 2 wrong marker */
static int perf_swap_disk_io(struct device *d, unsigned int dev, unsigned int block, int bytes, char *data, int write)
{
    struct blk_request req;
    struct buffer buf;
    unsigned int flags;
    int result;
    memset_b(&req, 0, sizeof(req)); memset_b(&buf, 0, sizeof(buf));
    buf.dev = dev; buf.block = block; buf.size = bytes; buf.data = data;
    req.dev = buf.dev; req.block = buf.block; req.size = buf.size;
    req.device = d; req.buffer = &buf;
    req.fn = write ? d->ops->write_block : d->ops->read_block;
    /* Completion and sleep are atomic with respect to the IDE interrupt. */
    SAVE_FLAGS(flags); CLI();
    add_blk_request(&req);
    run_blk_request(d);
    while(req.status != BR_COMPLETED) sleep(&req, PROC_UNINTERRUPTIBLE);
    result = req.errno;
    RESTORE_FLAGS(flags);
    return result == bytes ? 0 : -1;
}
static int perf_swap_page_io(struct device *d, unsigned int block, char *data, int write)
{
    return perf_swap_disk_io(d, PERF_SWAP_DEV, block, PAGE_SIZE, data, write);
}
static unsigned int perf_swap_pattern(unsigned int block, unsigned int word)
{
    return 0x5a386040U ^ (block * 0x9e3779b9U) ^ (word * 0x01010101U);
}
static void perf_swap_probe(void)
{
    struct device *d;
    unsigned int *p, n, i, block;
    static const unsigned int blocks[] = {1, 8192, 16383};
    static const char marker[] = PERF_SWAP_MAGIC;
    int blank, previous;
    /* hdb1 only; skip all primary-slave devices if root is on hdb. */
    if(MAJOR(kparms.rootdev) == 3 && (MINOR(kparms.rootdev) & 64)) return;
    if(!(d = get_device(BLK_DEV, PERF_SWAP_DEV)) || !d->device_data ||
       !d->ops->read_block || !d->ops->write_block ||
       ((unsigned int *)d->device_data)[65] != PERF_SWAP_KIB) return;
    if(!(p = (unsigned int *)kmalloc(PAGE_SIZE))) goto fail;
    if(perf_swap_page_io(d, 0, (char *)p, 0)) goto free_fail;
    /* Validate the complete header, including the zero-filled suffix. */
    for(n = 0; n < PAGE_SIZE; n++) {
        unsigned char expected = n < sizeof(marker) - 1 ? marker[n] : 0;
        if(((unsigned char *)p)[n] != expected) {
            perf_swap_probe_status = 2; kfree((unsigned int)p);
            printk("perf: swap transport skipped (scratch marker absent)\n"); return;
        }
    }
    for(i = 0; i < sizeof(blocks)/sizeof(blocks[0]); i++) {
        block = blocks[i];
        if(perf_swap_page_io(d, block, (char *)p, 0)) goto free_fail;
        blank = previous = 1;
        for(n = 0; n < PAGE_SIZE / sizeof(*p); n++) {
            if(p[n]) blank = 0;
            if(p[n] != perf_swap_pattern(block, n)) previous = 0;
        }
        if(!blank && !previous) goto free_fail;
        for(n = 0; n < PAGE_SIZE / sizeof(*p); n++) p[n] = perf_swap_pattern(block, n);
        if(perf_swap_page_io(d, block, (char *)p, 1)) goto free_fail;
        memset_b(p, 0, PAGE_SIZE);
        if(perf_swap_page_io(d, block, (char *)p, 0)) goto free_fail;
        for(n = 0; n < PAGE_SIZE / sizeof(*p); n++)
            if(p[n] != perf_swap_pattern(block, n)) goto free_fail;
    }
    kfree((unsigned int)p);
    perf_swap_probe_status = 1;
    printk("perf: swap transport PASS (3 x 4096 bytes, direct block queue; no paging)\n");
    return;
free_fail:
    kfree((unsigned int)p);
fail:
    perf_swap_probe_status = -1;
    printk("WARNING: perf swap transport failed; no paging enabled\n");
}
