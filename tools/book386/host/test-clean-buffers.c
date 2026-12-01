/* Exercise the actual clean-buffer selection and removal loop. */
#define PAGE_SIZE 4096U
#define BUFFER_DIRTY 4
#define BUFFER_LOCKED 2
#define SAVE_FLAGS(f) ((f)=interrupts)
#define CLI() (interrupts=0)
#define RESTORE_FLAGS(f) (interrupts=(f))

struct buffer {
    int size, flags;
    char *data;
    struct buffer *next, *firstborn, *next_sibling;
};
static struct buffer requests[6], *buffer_table;
static char pages[5][PAGE_SIZE] __attribute__((aligned(PAGE_SIZE)));
static unsigned int interrupts=1, wakes, freed, detached;
static struct { int free_pages, buffers_size; } kstat;

#ifdef NATIVE_TEST
extern void exit(int);
static void die(int code) { exit(code); }
#else
static void die(int code)
{
    __asm__ volatile("int $0x80"::"a"(1),"b"(code):"memory");
    for(;;) {}
}
#endif

static int get_free_buffer, buffer_wait;
static void wakeup(void *address) { (void)address; ++wakes; }
static void remove_from_hash(struct buffer *buf)
{
    if(buf!=requests && buf!=&requests[2] && buf!=&requests[4])
        die(90);
    ++detached;
}
static void remove_from_free_list(struct buffer *buf)
{
    if(!(buf->flags & BUFFER_LOCKED) || interrupts)
        die(91);
}
static void del_buffer_from_pool(struct buffer *buf)
{
    struct buffer **link=&buffer_table;
    while(*link && *link!=buf)
        link=&(*link)->next;
    if(!*link)
        die(92);
    *link=buf->next;
}
static int reclaim_siblings(struct buffer *buf)
{
    struct buffer *other=buf->next_sibling;
    if(other) {
        if(other->flags & (BUFFER_DIRTY|BUFFER_LOCKED))
            die(93);
        other->flags|=BUFFER_LOCKED;
        remove_from_free_list(other);
        remove_from_hash(other);
        kstat.buffers_size-=other->size/1024;
        del_buffer_from_pool(other);
    }
    return 0;
}
static void kfree(unsigned int addr)
{
    if(interrupts || (addr!=(unsigned int)pages[0] && addr!=(unsigned int)pages[3]))
        die(94);
    ++freed;
    ++kstat.free_pages;
}

#include "../clean-buffers.inc"

#ifdef NATIVE_TEST
int main(void)
#else
void _start(void)
#endif
{
    struct buffer *r=requests;
    unsigned int i;

    for(i=0; i<5; i++)
        r[i].next=&r[i+1];
    buffer_table=r;
    r[0].data=pages[0]; r[0].size=2048; r[0].next_sibling=&r[2];
    r[1].data=pages[1]; r[1].size=PAGE_SIZE; r[1].flags=BUFFER_DIRTY;
    r[2].data=pages[0]+2048; r[2].size=2048; r[2].firstborn=r;
    r[3].data=pages[2]; r[3].size=PAGE_SIZE; r[3].flags=BUFFER_LOCKED;
    r[4].data=pages[3]; r[4].size=PAGE_SIZE;
    r[5].data=pages[4]; r[5].size=1024;
    kstat.free_pages=10;
    kstat.buffers_size=17;
    if(perf_clean_buffer_pages()!=2 || !interrupts)
        die(1);
    perf_reclaim_clean_buffers(11);
    if(!interrupts || kstat.free_pages!=11 || buffer_table!=&r[1] ||
       r[1].next!=&r[3] || freed!=1 || detached!=2 || wakes!=2 ||
       kstat.buffers_size!=13 || perf_clean_buffer_pages()!=1)
        die(2);
    perf_reclaim_clean_buffers(13);
    if(!interrupts || kstat.free_pages!=12 || freed!=2 || detached!=3 ||
       wakes!=4 || kstat.buffers_size!=9 || perf_clean_buffer_pages()!=0)
        die(3);
    if(r[1].flags!=BUFFER_DIRTY || r[3].flags!=BUFFER_LOCKED ||
       r[1].next!=&r[3] || r[3].next!=&r[5])
        die(4);
    die(0);
}
