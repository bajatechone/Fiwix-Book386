/* Page-backed buffer descriptor cache. Only free slots use the next link.
 * Partial slabs are indexed by a doubly linked list; full slabs are detached.
 * An empty slab is returned to the ordinary page allocator immediately. */
struct perf_buf_slab {
    struct perf_buf_slab *prev, *next;
    struct buffer *free;
    unsigned int used;
    struct buffer slots[(PAGE_SIZE - 4 * sizeof(void *)) / sizeof(struct buffer)];
};
#define PERF_SLAB_SLOTS (sizeof(((struct perf_buf_slab *)0)->slots) / sizeof(struct buffer))
typedef char perf_slab_fits[(sizeof(struct perf_buf_slab) <= PAGE_SIZE) ? 1 : -1];
static struct perf_buf_slab *perf_partial;
static unsigned int perf_slab_pages, perf_slab_objects;

static void perf_slab_link(struct perf_buf_slab *s)
{
    s->prev = NULL; s->next = perf_partial;
    if(perf_partial) perf_partial->prev = s;
    perf_partial = s;
}
static void perf_slab_unlink(struct perf_buf_slab *s)
{
    if(s->prev) s->prev->next = s->next;
    else perf_partial = s->next;
    if(s->next) s->next->prev = s->prev;
    s->prev = s->next = NULL;
}
static struct buffer *perf_buffer_alloc(void)
{
    struct perf_buf_slab *s;
    struct buffer *b;
    unsigned int flags, i;
    SAVE_FLAGS(flags); CLI();
    if(!(s = perf_partial)) {
        RESTORE_FLAGS(flags);
        if(!(s = (struct perf_buf_slab *)kmalloc(PAGE_SIZE))) return NULL;
        s->used = 0;
        s->free = NULL;
        for(i = 0; i < PERF_SLAB_SLOTS; i++) {
            s->slots[i].next = s->free;
            s->free = &s->slots[i];
        }
        SAVE_FLAGS(flags); CLI();
        perf_slab_link(s);
        perf_slab_pages++;
    }
    b = s->free;
    s->free = b->next;
    if(++s->used == PERF_SLAB_SLOTS) perf_slab_unlink(s);
    perf_slab_objects++;
    RESTORE_FLAGS(flags);
    return b;
}
static void perf_buffer_free(struct buffer *b)
{
    struct perf_buf_slab *s = (struct perf_buf_slab *)((unsigned int)b & PAGE_MASK);
    unsigned int flags;
    int was_full;
    SAVE_FLAGS(flags); CLI();
    was_full = s->used == PERF_SLAB_SLOTS;
    b->next = s->free;
    s->free = b;
    perf_slab_objects--;
    if(--s->used == 0) {
        if(!was_full) perf_slab_unlink(s);
        perf_slab_pages--;
        RESTORE_FLAGS(flags);
        kfree((unsigned int)s);
        return;
    }
    if(was_full) perf_slab_link(s);
    RESTORE_FLAGS(flags);
}
void perf_buffer_slab_stats(unsigned int *pages, unsigned int *objects)
{
    unsigned int flags;
    SAVE_FLAGS(flags); CLI();
    *pages = perf_slab_pages; *objects = perf_slab_objects;
    RESTORE_FLAGS(flags);
}
