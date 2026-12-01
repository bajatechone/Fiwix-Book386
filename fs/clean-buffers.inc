/* A reclaimable buffer page has a complete, unlocked, clean group. */
static int clean_buffer_page(struct buffer *first)
{
    struct buffer *buf;
    unsigned int bytes=0;

    if(first->firstborn || !first->data || ((unsigned int)first->data & (PAGE_SIZE-1)))
        return 0;
    for(buf=first; buf; buf=buf->next_sibling) {
        if((buf->flags & (BUFFER_DIRTY|BUFFER_LOCKED)) || !buf->size ||
           (unsigned int)buf->size>PAGE_SIZE-bytes || buf->data!=first->data+bytes)
            return 0;
        bytes+=buf->size;
    }
    return bytes==PAGE_SIZE;
}

unsigned int perf_clean_buffer_pages(void)
{
    struct buffer *buf;
    unsigned int flags, pages=0;

    SAVE_FLAGS(flags); CLI();
    for(buf=buffer_table; buf; buf=buf->next)
        if(clean_buffer_page(buf))
            ++pages;
    RESTORE_FLAGS(flags);
    return pages;
}

void perf_reclaim_clean_buffers(unsigned int free_target)
{
    struct buffer *first, *next;
    unsigned int flags, address, reclaimed=0;

    /* The UP kernel cannot reschedule here. A clean, locked group needs
     * no writeback, allocation, or sleep during removal. */
    for(first=buffer_table; first; first=next) {
        SAVE_FLAGS(flags); CLI();
        if((unsigned int)kstat.free_pages>=free_target) {
            RESTORE_FLAGS(flags);
            break;
        }
        if(clean_buffer_page(first)) {
            address=(unsigned int)first->data;
            first->flags|=BUFFER_LOCKED;
            remove_from_free_list(first);
            reclaim_siblings(first);
            /* Removing siblings may have changed first->next. */
            next=first->next;
            remove_from_hash(first);
            kstat.buffers_size-=first->size/1024;
            del_buffer_from_pool(first);
            kfree(address);
            ++reclaimed;
        } else {
            next=first->next;
        }
        RESTORE_FLAGS(flags);
    }
    if(reclaimed) {
        wakeup(&get_free_buffer);
        wakeup(&buffer_wait);
    }
}
