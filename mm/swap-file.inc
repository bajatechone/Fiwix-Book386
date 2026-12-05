/* One preallocated ext2 swap file. Keep an inode reference and map its
 * data blocks before enabling paging. No filesystem I/O in the pager. */
#define SWAP_FILE_PATH "/swapfile"
struct swap_extent {
    unsigned int first, block, count;
};
static struct swap_extent *swap_map;
static unsigned int swap_extents, swap_blocksize;
static struct inode *swap_inode;
static int swap_file_io(struct device *, unsigned int, char *, int);

int perf_swap_uses_file(void)
{
    return swap_inode != NULL;
}

int perf_swap_file_busy(const struct inode *i)
{
    return i && i == swap_inode;
}

int perf_swap_file_disk(__dev_t dev)
{
    return swap_inode && MAJOR(dev) == MAJOR(swap_inode->dev) &&
           (MINOR(dev) >> 6) == (MINOR(swap_inode->dev) >> 6);
}

static int swap_file_buffer(const struct buffer *buf)
{
    unsigned int n, start, end, first, last;
    if(!perf_swap_file_disk(buf->dev)) return 0;
    /* Raw aliases on this IDE drive may use a different block size. */
    if(buf->dev != swap_inode->dev) return 1;
    start = buf->block * (buf->size / BPS);
    end = start + buf->size / BPS;
    for(n = 0; n < swap_extents; n++) {
        first = swap_map[n].block * (swap_blocksize / BPS);
        last = first + swap_map[n].count * (swap_blocksize / BPS);
        if(start < last && first < end) return 1;
    }
    return 0;
}

static void swap_file_release(void)
{
    struct inode *i = swap_inode;
    swap_inode = NULL;
    if(swap_map) kfree((unsigned int)swap_map);
    swap_map = NULL;
    swap_extents = 0;
    if(i) iput(i);
}

static int swap_file_prepare(struct device **device, char *path)
{
    struct device *d;
    struct inode *i;
    struct swap_extent *extent;
    unsigned int flags, limit, n, j;
    int err, block;
    char *header;
    static const char magic[] = "FIWIX-SWAP-FILE-1";

    if((err = namei(path, &i, NULL, !FOLLOW_LINKS))) return err;
    SAVE_FLAGS(flags); CLI();
    if(i->ops != &ext2_file_ops || i->dev != kparms.rootdev ||
       MAJOR(i->dev) != 3 || !(MINOR(i->dev) & 63) ||
       i->i_uid || i->i_nlink != 1 || (i->i_mode & 0777) != 0600 ||
       i->i_size != PERF_SWAP_SLOTS * PAGE_SIZE || IS_RDONLY_FS(i) ||
       i->count != 1 || (i->state & INODE_LOCKED)) {
        RESTORE_FLAGS(flags);
        iput(i);
        return -EINVAL;
    }
    swap_inode = i;
    RESTORE_FLAGS(flags);

    err = -EINVAL;
    d = get_device(BLK_DEV, i->dev);
    if(!d || !d->device_data || !d->ops->read_block || !d->ops->write_block) goto fail;
    swap_blocksize = i->sb->s_blocksize;
    if(swap_blocksize != 1024 && swap_blocksize != 2048 && swap_blocksize != PAGE_SIZE) goto fail;
    limit = ((unsigned int *)d->device_data)[MINOR(i->dev)] / (swap_blocksize / 1024);
    if(limit > i->sb->u.ext2.sb.s_blocks_count) limit = i->sb->u.ext2.sb.s_blocks_count;
    err = -ENOMEM;
    swap_map = (struct swap_extent *)kmalloc(PAGE_SIZE);
    if(!swap_map) goto fail;
    for(n = 0; n < i->i_size / swap_blocksize; n++) {
        block = bmap(i, n * swap_blocksize, FOR_READING);
        err = -EINVAL;
        if(block <= 0 || (unsigned int)block >= limit) goto fail;
        for(j = 0; j < swap_extents; j++) {
            extent = &swap_map[j];
            if((unsigned int)block >= extent->block &&
               (unsigned int)block - extent->block < extent->count) goto fail;
        }
        if(swap_extents) {
            extent = &swap_map[swap_extents - 1];
            if((unsigned int)block == extent->block + extent->count) {
                extent->count++;
                continue;
            }
        }
        err = -ENOSPC;
        if(swap_extents == PAGE_SIZE / sizeof(*extent)) goto fail;
        extent = &swap_map[swap_extents++];
        extent->first = n;
        extent->block = block;
        extent->count = 1;
    }
    invalidate_inode_pages(i);
    sync_buffers(0);
    err = invalidate_matching_buffers(swap_file_buffer);
    if(err) goto fail;
    header = (char *)kmalloc(PAGE_SIZE);
    err = -ENOMEM;
    if(!header) goto fail;
    err = swap_file_io(d, 0, header, 0) ? -EIO :
          memcmp(header, magic, sizeof(magic)) ? -EINVAL : 0;
    kfree((unsigned int)header);
    if(err) goto fail;
    *device = d;
    return 0;
fail:
    swap_file_release();
    return err;
}

static int swap_file_io(struct device *d, unsigned int slot, char *data, int write)
{
    unsigned int n, block, logical, bytes;
    logical = slot * (PAGE_SIZE / swap_blocksize);
    while(logical < (slot + 1) * (PAGE_SIZE / swap_blocksize)) {
        for(n = 0; n < swap_extents; n++) {
            const struct swap_extent *extent = &swap_map[n];
            if(logical < extent->first || logical - extent->first >= extent->count) continue;
            block = extent->block + logical - extent->first;
            bytes = swap_blocksize;
            if(!(logical % (PAGE_SIZE / swap_blocksize)) &&
               !(block % (PAGE_SIZE / swap_blocksize)) &&
               extent->count - (logical - extent->first) >= PAGE_SIZE / swap_blocksize)
                bytes = PAGE_SIZE;
            if(perf_swap_disk_io(d, swap_inode->dev, block / (bytes / swap_blocksize), bytes, data, write))
                return -1;
            logical += bytes / swap_blocksize;
            data += bytes;
            break;
        }
        if(n == swap_extents) return -1;
    }
    return 0;
}
