/* Native / freestanding 32-bit compile harness for the actual paging code.
 * Fake page allocator, PTEs, IRQ exclusion and exact 4KiB disk I/O. */
#define PAGE_SIZE 4096U
#define PAGE_SHIFT 12
#define PAGE_MASK (~4095U)
#define PAGE_PRESENT 1U
#define PAGE_RW 2U
#define PAGE_USER 4U
#define PAGE_NOALLOC 0x200U
#define PERF_SWAP_PTE 0x400U
#define PERF_PTE_SWAPPED(e) (((e)&(PAGE_PRESENT|PERF_SWAP_PTE))==PERF_SWAP_PTE)
#define PAGE_RESERVED 0x100U
#define PAGE_LOCKED 1U
#define PAGE_BUDDYLOW 0x10U
#define PROT_NONE 0
#define PROT_READ 1
#define PROT_WRITE 2
#define MAP_TYPE 15U
#define MAP_PRIVATE 2U
#define MAP_SHARED 1U
#define MAP_LOCKED 0x2000U
#define ZERO_PAGE 0x80000000U
#define P_BSS 3
#define P_HEAP 4
#define P_MMAP 6
#define P_STACK 5
#define BLK_DEV 1
#define PERF_SWAP_DEV 0x341
#define GET_PGDIR(a) (((a)>>22)&1023U)
#define GET_PGTBL(a) (((a)>>12)&1023U)
#define PT_ENTRIES 1024U
#define IS_SUPERUSER (1)
#define EPERM 1
#define ENOMEM 12
#define EBUSY 16
#define ENODEV 19
#define EINVAL 22
#define EIO 5
#define PF_SWAPSAFE 0x20U
#define PF_SWAPPIN 0x40U
#define PROC_IDLE 5
static int need_resched;
#define __size_t unsigned int
static unsigned int irq=1;
#define SAVE_FLAGS(f) ((f)=irq)
#define CLI() (irq=0)
#define RESTORE_FLAGS(f) (irq=(f))
static unsigned char ram[256][4096] __attribute__((aligned(4096)));
static unsigned char disk[16384][4096];
#define PAGE_OFFSET ((unsigned int)(unsigned long)ram)
#define P2V(addr) ((addr) < PAGE_OFFSET ? (addr) + PAGE_OFFSET : (addr))
#define V2P(v) ((v)-(unsigned int)(unsigned long)ram)
struct page { int count; unsigned int flags,inode; };
static struct page page_table[256];
struct vma { unsigned int start,end,flags,prot,s_type,offset; void *inode; struct vma *next; };
struct proc { unsigned int flags,state,pid; struct proc *next; struct {unsigned int cr3;} tss; unsigned int rss; struct {unsigned int ru_majflt;} usage; struct vma *vma_table; };
static struct proc owner,*current=&owner,head,remote;
static struct proc *proc_table_head=&head;
static unsigned int *kpage_dir;
#define NR_PROCS 64
#define PF_KPROC 1
#define PROC_ZOMBIE 3
#define PERF_SWAP_USER_PDES 768U
#define FOR_EACH_PROCESS(p) p=proc_table_head->next; while(p)
static void memset_b(void *d,unsigned int val,unsigned int n){unsigned char *p=d;while(n--)*p++=val;}
static int sprintk(char *b,const char *s,...){(void)b;(void)s;return 0;}
static struct { unsigned int free_pages, min_free_pages; } kstat={255,172};
struct device { int unused; }; static struct device dev;
static int perf_swap_probe_status=1, fail_read,fail_write,fail_alloc,panic_code;
#ifdef NATIVE_TEST
extern void exit(int);
static void die(int c){exit(c);}
#else
static void die(int c){__asm__ volatile("int $0x80"::"a"(1),"b"(c):"memory");for(;;){}}
#endif
#define PANIC(s) do{(void)(s);panic_code=1;die(99);}while(0)
static void printk(const char *s,...){(void)s;}
static struct device *get_device(int t,int d){return t==BLK_DEV&&d==PERF_SWAP_DEV?&dev:0;}
static int is_valid_page(unsigned int p){return p<256;}
static void invalidate_tlb(void){}
static void memset_l(void *d,unsigned int val,unsigned int n){unsigned int *p=d;while(n--)*p++=val;}
static unsigned int kmalloc(unsigned int n){unsigned int i;if(n!=4096||fail_alloc)return 0;for(i=1;i<256;i++)if(!page_table[i].count){page_table[i].count=1;kstat.free_pages--;return P2V(i*4096);}return 0;}
static void kfree(unsigned int p){unsigned int i=V2P(p)/4096;if(i>=256||!page_table[i].count)die(98);if(!--page_table[i].count){page_table[i].flags=0;page_table[i].inode=0;kstat.free_pages++;}}
static int strcmp(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a-*b;}
static int malloc_name(const char *s,char **p){char *q;*p=q=(char*)(unsigned long)kmalloc(4096);if(!q)return -ENOMEM;while((*q++=*s++));return 0;}
typedef int __pid_t;
static struct proc *get_proc_by_pid(__pid_t pid)
{
    struct proc *p;
    for(p=proc_table_head->next; p; p=p->next)
        if(p->pid==(unsigned int)pid)
            return p;
    return 0;
}
static unsigned int clean_cache_frames[2], clean_cache_count;
static void perf_reclaim_clean_buffers(unsigned int target)
{
    while(kstat.free_pages<target && clean_cache_count)
        kfree(clean_cache_frames[--clean_cache_count]);
}
static void (*during_read)(void);
static int perf_swap_page_io(struct device *d,unsigned int block,char *data,int write)
{
    unsigned int i;
    if(d!=&dev || block>=16384 || (write?fail_write:fail_read))
        return -1;
    if(!write && during_read) {
        void (*action)(void)=during_read;
        during_read=0;
        action();
    }
    for(i=0; i<4096; i++)
        if(write)
            disk[block][i]=data[i];
        else
            data[i]=disk[block][i];
    return 0;
}
static int write_page(struct page *pg,void *inode,unsigned int offset,unsigned int len){(void)pg;(void)inode;(void)offset;(void)len;return 0;}
#include "../swap-paging.inc"
#include "../free-vma.inc"
static unsigned int all[16380];
static void check(int ok,int c){if(!ok)die(c);}
static void fault_remote_during_drain(void)
{
    struct proc *saved=current;
    check(swap_transition && swap_pending==1, 60);
    current=&remote;
    check(perf_swap_in(remote.vma_table->start, remote.vma_table)==1, 61);
    current=saved;
}
static void remove_remote_during_drain(void)
{
    unsigned int *pte=swap_pte(&remote, remote.vma_table->start);
    unsigned int entry=*pte;

    check(swap_pending==1 && PERF_PTE_SWAPPED(entry), 66);
    *pte=0;
    perf_swap_put(entry);
    owner.next=0;
}
static unsigned int make_page(unsigned int *pte,unsigned int value){unsigned int va=kmalloc(4096);check(va!=0,90);memset_l((void*)(unsigned long)va,value,1024);*pte=V2P(va)|7;current->rss++;return va;}
#ifdef NATIVE_TEST
int main(void){
#else
void _start(void){
#endif
 unsigned int i,j,s,e,va,dir,tab,*tbl,*pd,before,seed=1; static unsigned char scratch[4096]; struct swap_audit_result audit;struct vma v={0x400000,0x440000,MAP_PRIVATE|ZERO_PAGE,PROT_READ|PROT_WRITE,P_BSS,0,0,0};
 head.next=&owner; owner.pid=42; check(perf_swap_in(v.start,&v)==0,26);
 check(P2V(0x39107U & PAGE_MASK)==PAGE_OFFSET+0x39000U,27);
 perf_swap_enable();check(perf_swap_total()==16380&&kstat.free_pages==251,1);
 for(i=0;i<16380;i++){all[i]=swap_take();check(all[i]&&swap_ref(all[i])&&*swap_ref(all[i])==1,2);}
 check(!swap_take()&&swap_used==16380&&perf_swap_free()==0,3);
 for(i=0;i<16380;i++)check(swap_hold(all[i])==0,4);
 for(i=0;i<16380;i++)check(swap_drop(all[i])==0&&swap_used==16380,5);
 for(i=0;i<16380;i++)check(swap_drop(all[i])==0,6);
 check(!swap_used&&swap_drop(all[0])<0&&swap_hold(0)<0,7);
 for(i=0;i<100000;i++){seed=seed*1664525U+1013904223U;s=swap_take();check(s&&swap_hold(s)==0&&swap_drop(s)==0&&swap_drop(s)==0,8);}
 dir=kmalloc(4096);tab=kmalloc(4096);pd=(void*)(unsigned long)dir;tbl=(void*)(unsigned long)tab;owner.tss.cr3=V2P(dir);owner.vma_table=&v;owner.rss=2;pd[1]=V2P(tab)|7;
 va=make_page(&tbl[0],0x12345678);e=tbl[0];before=kstat.free_pages;
 fail_write=1;check(swap_evict_owner(&owner,&tbl[0],e)<0&&tbl[0]==e&&kstat.free_pages==before&&!swap_used,9);fail_write=0;
 check(swap_evict_owner(&owner,&tbl[0],e)==1&&PERF_PTE_SWAPPED(tbl[0])&&kstat.free_pages==before+1&&swap_used==1,10);e=tbl[0];s=e>>12;
 swap_audit_scan(scratch,&audit);check(audit.live==1&&audit.allocated==1&&!audit.mismatches&&!audit.invalid&&audit.owner[0].refs==1&&irq,30);
 check(perf_swap_dup(e)==0&&*swap_ref(s)==2&&swap_drain_refs()==2,11);
 swap_audit_scan(scratch,&audit);check(audit.mismatches==1&&audit.live==1,31);
 tbl[1]=e;swap_audit_scan(scratch,&audit);check(!audit.mismatches&&audit.live==2&&audit.allocated==1,32);tbl[1]=0;
 swap_pending=1;swap_audit_scan(scratch,&audit);check(audit.busy&&irq,33);swap_pending=0;
 fail_read=1;check(perf_swap_in(v.start,&v)<0&&tbl[0]==e&&*swap_ref(s)==2,12);fail_read=0;
 fail_alloc=1;check(perf_swap_in(v.start,&v)<0&&tbl[0]==e&&*swap_ref(s)==2,13);fail_alloc=0;
 check(perf_swap_in(v.start,&v)==1&&*swap_ref(s)==1&&swap_used==1,14);
 va=P2V(tbl[0]&PAGE_MASK);for(j=0;j<1024;j++)check(((unsigned int*)(unsigned long)va)[j]==0x12345678,15);
 ((unsigned int*)(unsigned long)va)[0]=0xdeadbeef;
 /* Restore child's copied swap entry independently; parent writes cannot affect disk snapshot. */
 tbl[1]=e;check(perf_swap_in(v.start+4096,&v)==1&&!swap_used,16);va=P2V(tbl[1]&PAGE_MASK);for(j=0;j<1024;j++)check(((unsigned int*)(unsigned long)va)[j]==0x12345678,17);
 for(i=2;i<64;i++)make_page(&tbl[i],i);
 /* Zero-only eviction uses no disk slot; nonzero at last word must not
  * be mistaken for zero. */
 va=P2V(tbl[63]&PAGE_MASK);memset_l((void *)(unsigned long)va,0,1024);
 before=swap_outs;check(swap_evict_owner(&owner,&tbl[63],tbl[63])==1&&!tbl[63]&&!swap_used&&swap_outs==before&&swap_zero_pages==1,56);
 va=make_page(&tbl[63],0);((unsigned int *)(unsigned long)va)[1023]=1;
 check(swap_evict_owner(&owner,&tbl[63],tbl[63])==1&&PERF_PTE_SWAPPED(tbl[63])&&swap_used==1,57);
 check(perf_swap_in(v.start+63*4096,&v)==1&&!swap_used,58);
 check(((unsigned int *)(unsigned long)P2V(tbl[63]&PAGE_MASK))[1023]==1,59);
 /* Force low memory, then ensure a locked, shared and faulting page survive. */
 page_table[tbl[2]>>12].flags=PAGE_LOCKED;page_table[tbl[3]>>12].count=2;
 /* A clean cache hit must leave anonymous PTEs intact and avoid writes. */
 for(i=0;i<2;i++)clean_cache_frames[clean_cache_count++]=kmalloc(4096);
 kstat.min_free_pages=kstat.free_pages-SWAP_MARGIN;
 check(kstat.free_pages==swap_low(),70);
 before=swap_outs;perf_swap_reclaim(v.start+4*4096,v.start,v.start+4096);
 check(swap_outs==before && !clean_cache_count && perf_swap_cache_frames()==2 &&
       perf_swap_cache_avoided()==1 && perf_swap_reclaims()==0,71);
 kstat.min_free_pages=172;
 while(kstat.free_pages>172)check(kmalloc(4096)!=0,18);
 before=swap_outs;perf_swap_reclaim(v.start+4*4096,v.start,v.start+4096);
 check(swap_outs>before&&swap_outs-before<=32&&swap_used==swap_outs-before,19);
 check(kstat.free_pages>kstat.min_free_pages,28);
 check(perf_swap_reclaims()==1 && perf_swap_empty()==0,29);
 for(i=0;i<=4;i++)check(tbl[i]&PAGE_PRESENT,20);
 /* Swapoff must preserve swap when resident headroom is insufficient. */
 check(sys_swapoff("/dev/hdb1")==-ENOMEM,21);
 page_table[tbl[3]>>12].count=1;page_table[tbl[2]>>12].flags=0;
 swap_audit_scan(scratch,&audit);check(!audit.mismatches&&!audit.invalid&&audit.live==swap_used,34);
 free_vma_pages(&v,v.start,v.end-v.start);check(!swap_used&&!pd[1],22);
 tab=kmalloc(4096);tbl=(void*)(unsigned long)tab;memset_l(tbl,0,1024);pd[1]=V2P(tab)|7;owner.rss++;
 s=swap_take();tbl[0]=(s<<12)|PERF_SWAP_PTE;owner.vma_table=0;
 perf_swap_purge_current();check(!swap_used&&!pd[1]&&swap_exit_purged==1&&irq,35);
 /* Remote owner is never evicted unless parked and pinned. */
 owner.vma_table=&v; remote.pid=43; owner.next=&remote; remote.state=1;
 remote.vma_table=&v; remote.tss.cr3=V2P(kmalloc(4096));
 { unsigned int *rd=(void*)(unsigned long)P2V(remote.tss.cr3),*rt;
   unsigned int rv=kmalloc(4096); memset_l(rd,0,1024); memset_l((void *)(unsigned long)rv,0,1024); rd[1]=V2P(rv)|7; rt=(void*)(unsigned long)rv;
   make_page(&rt[0],0x197386U); owner.rss--; remote.rss=3;
   check(!swap_pin_next(0),36); check(swap_evict_owner(&remote,&rt[0],rt[0])==0,37);
   remote.flags=PF_SWAPSAFE; check(swap_pin_next(0)==&remote&&(remote.flags&PF_SWAPPIN),38);
   check(!swap_pin_next(0),39); fail_write=1;
   check(swap_evict_owner(&remote,&rt[0],rt[0])<0&&!swap_used&&(rt[0]&PAGE_PRESENT),40); fail_write=0;
   check(swap_evict_owner(&remote,&rt[0],rt[0])==1&&swap_remote_outs==1&&swap_used==1,41);
   swap_unpin(&remote); check(!(remote.flags&PF_SWAPPIN)&&need_resched,42);
   swap_audit_scan(scratch,&audit);check(!audit.mismatches&&!audit.invalid&&audit.live==1,43);
   /* Exercise real pressure-driven remote selection with the owner parked.
    * Also verify reverse scanning chooses high addresses first. */
   { unsigned int c=0x440000U, old_remote=swap_remote_outs;
     for(i=1;i<40;i++) { make_page(&rt[i],i); owner.rss--; remote.rss++; }
     check(swap_pin_next(0)==&remote,49);
     check(swap_scan(&remote,~0U,~0U,~0U,c,1,1,&c)==1 && PERF_PTE_SWAPPED(rt[39]),50);
     swap_unpin(&remote);
     while(kstat.free_pages>172)check(kmalloc(4096)!=0,51);
     perf_swap_reclaim(v.start,v.start,v.start);
     check(swap_remote_outs>old_remote+1 && !(remote.flags&PF_SWAPPIN),52);
     swap_audit_scan(scratch,&audit);check(!audit.mismatches&&!audit.invalid&&audit.live==swap_used,53);
     /* Artificial mock watermark makes room for the conditional drain. */
     kstat.min_free_pages=0;
   }
   /* Test rollback on read failure, then restore from a process that
    * is not safe to evict. Its own fault races the drain's copied frame. */
   check(kstat.free_pages>swap_low()+swap_drain_refs()+2U,44);
   remote.flags=0;
   e=rt[0]; before=kstat.free_pages;
   fail_read=1;
   check(sys_swapoff("/dev/hdb1")==-EIO && swap_enabled && !swap_transition &&
         !swap_pending && rt[0]==e && kstat.free_pages==before,62);
   fail_read=0;
   for(i=0; i<2; i++) {
       clean_cache_frames[clean_cache_count]=kmalloc(4096);
       check(clean_cache_frames[clean_cache_count]!=0,63);
       ++clean_cache_count;
   }
   kstat.min_free_pages=kstat.free_pages-swap_drain_refs()-SWAP_MARGIN;
   check(swap_low()+swap_drain_refs()+2U==kstat.free_pages+2U,64);
   during_read=fault_remote_during_drain;
   before=swap_ins;
   e=swap_drain_refs();
   check(sys_swapoff("/dev/hdb1")==0 && !swap_used && !swap_enabled &&
         !swap_pending && !clean_cache_count && !during_read && swap_ins-before==e,45);
   kstat.min_free_pages=0;
   check(*(unsigned int *)(unsigned long)P2V(rt[0]&PAGE_MASK)==0x197386U,46);
   check(!(remote.flags&PF_SWAPPIN),47);
   for(i=0; i<40; i++) {
       check((rt[i]&PAGE_PRESENT)!=0,54);
       check(*(unsigned int *)(unsigned long)P2V(rt[i]&PAGE_MASK)==(i?i:0x197386U),55);
   }
   check(sys_swapon("/dev/hdb1",0)==0,67);
   remote.flags=PF_SWAPPIN;
   check(swap_evict_owner(&remote,&rt[0],rt[0])==1,68);
   swap_unpin(&remote);
   before=swap_ins;
   during_read=remove_remote_during_drain;
   check(sys_swapoff("/dev/hdb1")==0 && !swap_used && !swap_enabled &&
         !swap_pending && !rt[0] && !during_read && swap_ins==before,69);
   for(i=1; i<40; i++)
       kfree(P2V(rt[i]&PAGE_MASK));
   kfree(rv);
   kfree(P2V(remote.tss.cr3));
 }
 owner.next=0; owner.vma_table=0;
 check(sys_swapon("/dev/hdb1",0)==0,48);
 check(sys_swapoff("/dev/hdb1")==0&&!perf_swap_total(),23);
 check(sys_swapon("/dev/hdb1",0)==0&&perf_swap_total()==16380&&irq,24);
 check(sys_swapoff("/dev/hdb1")==0&&!swap_used&&irq&&!panic_code,25);
 die(0);
}
