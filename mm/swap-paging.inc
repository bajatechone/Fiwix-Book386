/* UP i386 private anonymous paging. Remote eviction uses a safe point
 * and scheduler pin. Swapoff can restore an existing entry after checking
 * that it still belongs to the same address space. */
#include "swap-slots.inc"
static struct device *swap_device;
#ifndef NATIVE_TEST
#include "swap-file.inc"
#endif

static int swap_slot_io(struct device *d, unsigned int slot, char *data, int write)
{
#ifndef NATIVE_TEST
    if(swap_inode) return swap_file_io(d, slot, data, write);
#endif
    return perf_swap_page_io(d, slot, data, write);
}
static unsigned int swap_enabled, swap_outs, swap_ins, swap_errors, swap_transition;
static unsigned int swap_cursor, swap_reclaim_calls, swap_reclaim_empty;
static unsigned int swap_pending, swap_exit_purged;
static unsigned int swap_remote_outs, swap_scan_pid, swap_last_fault, swap_reverse;
static unsigned int swap_zero_pages;
/* C7E: clean cache first at user-mode allocation safe points. */
static unsigned int swap_cache_passes, swap_cache_frames, swap_cache_avoided;
unsigned int perf_swap_cache_passes(void) { return swap_cache_passes; }
unsigned int perf_swap_cache_frames(void) { return swap_cache_frames; }
unsigned int perf_swap_cache_avoided(void) { return swap_cache_avoided; }
unsigned int perf_swap_zero(void) { return swap_zero_pages; }
unsigned int perf_swap_remote(void) { return swap_remote_outs; }
/* Preserve allocator headroom. Reclaim clean cache to the high watermark
 * before scanning anonymous mappings. No disk I/O in the cache pass. */
#define SWAP_MARGIN 32U
#define SWAP_BATCH 32U
static unsigned int swap_low(void)
{
    return (unsigned int)kstat.min_free_pages + SWAP_MARGIN;
}
unsigned int perf_swap_reclaims(void) { return swap_reclaim_calls; }
unsigned int perf_swap_empty(void) { return swap_reclaim_empty; }

unsigned int perf_swap_total(void) { return swap_enabled ? PERF_SWAP_USABLE : 0; }
unsigned int perf_swap_free(void) { return swap_enabled ? PERF_SWAP_USABLE-swap_used : 0; }
unsigned int perf_swap_reads(void) { return swap_ins; }
unsigned int perf_swap_writes(void) { return swap_outs; }
unsigned int perf_swap_errors(void) { return swap_errors; }

static void swap_enable_device(struct device *device)
{
    unsigned int i;
    swap_device=device;
    if(!swap_device) return;
    for(i=0;i<4;i++) {
        swap_refs[i]=(unsigned char *)kmalloc(PAGE_SIZE);
        if(!swap_refs[i]) {
            while(i) { --i; kfree((unsigned int)swap_refs[i]); swap_refs[i]=0; }
            swap_device=0;
            printk("WARNING: swap metadata allocation failed; paging disabled\n");
            return;
        }
        memset_l(swap_refs[i],0,PAGE_SIZE/4);
    }
    swap_enabled=1;
    printk("perf: experimental swap active (%u KiB, 16 KiB metadata; private anonymous safe-point reclaim)\n",PERF_SWAP_USABLE*4);
}

static void perf_swap_enable(void)
{
    if(perf_swap_probe_status == 1)
        swap_enable_device(get_device(BLK_DEV, PERF_SWAP_DEV));
}

void perf_swap_put(unsigned int entry)
{
    unsigned int flags;
    SAVE_FLAGS(flags); CLI();
    if(swap_drop(entry>>PAGE_SHIFT)) PANIC("invalid swap release\n");
    RESTORE_FLAGS(flags);
}
int perf_swap_dup(unsigned int entry)
{
    unsigned int flags; int r;
    SAVE_FLAGS(flags); CLI(); r=swap_hold(entry>>PAGE_SHIFT); RESTORE_FLAGS(flags);
    return r;
}
#ifndef PERF_SWAP_USER_PDES
#define PERF_SWAP_USER_PDES GET_PGDIR(PAGE_OFFSET)
#endif
static unsigned int *swap_user_dir(struct proc *p)
{
    unsigned int cr3=p->tss.cr3;
    if(!cr3 || (p->flags&PF_KPROC) || p->state==PROC_ZOMBIE ||
       !is_valid_page(cr3>>PAGE_SHIFT) || cr3==V2P((unsigned int)kpage_dir)) return 0;
    return (unsigned int *)P2V(cr3);
}
static unsigned int *swap_pte(struct proc *p,unsigned int addr)
{
    unsigned int *dir=(unsigned int *)P2V(p->tss.cr3), d=dir[GET_PGDIR(addr)];
    if(!(d&PAGE_PRESENT)) return 0;
    return &((unsigned int *)P2V(d&PAGE_MASK))[GET_PGTBL(addr)];
}

static struct vma *swap_owner_vma(struct proc *owner, unsigned int addr)
{
    struct vma *vma;

    for(vma=owner->vma_table; vma; vma=vma->next) {
        if(addr >= (vma->start & PAGE_MASK) && addr < vma->end)
            return vma;
    }
    return 0;
}

/* Return 1 when the mapping is resident, 0 when it disappeared or was
 * never swapped, or a negative errno. Hold the slot across disk I/O:
 * during swapoff a remote process can run, fault, fork, or unmap. */
static int swap_restore(struct proc *owner, unsigned int addr, struct vma *vma)
{
    unsigned int *pte, entry, slot, physical, flags, cr3;
    __pid_t pid;
    int local, result;

    if(!swap_enabled)
        return 0;
    local=owner==current;
    if(!local && !swap_transition)
        return -EBUSY;
    pte=swap_pte(owner, addr);
    if(!pte || !PERF_PTE_SWAPPED(*pte))
        return 0;
    if(!vma || vma->prot==PROT_NONE || !swap_device)
        return -EINVAL;
    pid=owner->pid;
    cr3=owner->tss.cr3;
    entry=*pte;
    slot=entry>>PAGE_SHIFT;
    SAVE_FLAGS(flags); CLI();
    if(swap_hold(slot)) {
        RESTORE_FLAGS(flags);
        return -EIO;
    }
    ++swap_pending;
    RESTORE_FLAGS(flags);

    physical=kmalloc(PAGE_SIZE);
    if(!physical)
        result=-ENOMEM;
    else
        result=swap_slot_io(swap_device, slot, (char *)physical, 0) ? -EIO : 0;

    SAVE_FLAGS(flags); CLI();
    if(result==-EIO)
        ++swap_errors;
    if(result)
        goto finish;
    if(!local) {
        /* Reacquire everything that can have changed while waiting. */
        owner=get_proc_by_pid(pid);
        if(!owner || owner->tss.cr3!=cr3 || !swap_user_dir(owner))
            goto finish;
        pte=swap_pte(owner, addr);
        if(!pte || *pte!=entry)
            goto finish;
        vma=swap_owner_vma(owner, addr);
        if(!vma || vma->prot==PROT_NONE) {
            result=-EINVAL;
            goto finish;
        }
    } else if(*pte!=entry) {
        /* A concurrent swapoff may have restored this mapping first. */
        result=(*pte & PAGE_PRESENT) ? 1 : -EIO;
        goto finish;
    }
    *pte=V2P(physical)|PAGE_PRESENT|PAGE_USER|(vma->prot&PROT_WRITE?PAGE_RW:0);
    physical=0;
    owner->rss++;
    owner->usage.ru_majflt++;
    swap_ins++;
    if(swap_drop(slot))
        PANIC("invalid swap read reference\n");
    if(local)
        invalidate_tlb();
    result=1;

finish:
    if(swap_drop(slot))
        PANIC("invalid in-flight swap read reference\n");
    --swap_pending;
    RESTORE_FLAGS(flags);
    if(physical)
        kfree(physical);
    return result;
}

int perf_swap_in(unsigned int addr,struct vma *vma)
{ return swap_restore(current,addr,vma); }

static int swap_eligible(struct vma *v)
{
    return !v->inode && (v->flags&MAP_TYPE)==MAP_PRIVATE && (v->flags&ZERO_PAGE) &&
        !(v->flags&MAP_LOCKED) && (v->prot&PROT_WRITE) &&
        (v->s_type==P_BSS || v->s_type==P_HEAP || v->s_type==P_MMAP);
}
/* Current owner is blocked during I/O; a remote owner is scheduler-pinned. */
static int swap_evict_owner(struct proc *owner,unsigned int *pte,unsigned int entry)
{
    unsigned int flags,slot,pa=entry&PAGE_MASK,j,*data; struct page *pg;
    if(owner!=current && !(owner->flags&PF_SWAPPIN)) return 0;
    if((entry&(PAGE_PRESENT|PAGE_USER|PAGE_NOALLOC))!=(PAGE_PRESENT|PAGE_USER)) return 0;
    if(!is_valid_page(pa>>PAGE_SHIFT)) return 0;
    pg=&page_table[pa>>PAGE_SHIFT];
    if(pg->count!=1 || pg->inode || (pg->flags&(PAGE_RESERVED|PAGE_LOCKED|PAGE_BUDDYLOW))) return 0;
    /* Only called on private ZERO_PAGE VMAs. A completely zero frame
     * can be restored by the existing demand-zero fault path; no slot
     * and no disk transfer. Nonzero frames normally exit on word 0. */
    if(!swap_enabled || swap_transition) return 0;
    data=(unsigned int *)P2V(pa);
    for(j=0;j<PAGE_SIZE/sizeof(*data);j++) if(data[j]) break;
    if(j==PAGE_SIZE/sizeof(*data)) {
        SAVE_FLAGS(flags); CLI();
        *pte=0; owner->rss--; swap_zero_pages++;
        if(owner==current) invalidate_tlb();
        kfree(P2V(pa)); RESTORE_FLAGS(flags); return 1;
    }
    SAVE_FLAGS(flags); CLI(); slot=swap_enabled && !swap_transition ? swap_take() : 0;
    if(slot) ++swap_pending;
    RESTORE_FLAGS(flags);
    if(!slot) return 0;
    if(swap_slot_io(swap_device,slot,(char *)P2V(pa),1)) {
        SAVE_FLAGS(flags); CLI(); swap_drop(slot); --swap_pending; swap_errors++; RESTORE_FLAGS(flags);
        return -1;
    }
    SAVE_FLAGS(flags); CLI();
    *pte=(slot<<PAGE_SHIFT)|PERF_SWAP_PTE;
    owner->rss--; swap_outs++; --swap_pending;
    if(owner!=current) ++swap_remote_outs;
    else invalidate_tlb();
    kfree(P2V(pa)); RESTORE_FLAGS(flags);
    return 1;
}

/* Select a remote process only while it is at an explicit safe point.
 * UP kernel does not preempt kernel code; pin is checked by the scheduler.
 * Never hold a process-list pointer across a sleeping disk transfer unless
 * it is the pinned owner. A wakeup may change state but cannot run it. */
static struct proc *swap_pin_next(unsigned int after)
{
    struct proc *p,*best=0; unsigned int flags;
    SAVE_FLAGS(flags); CLI();
    FOR_EACH_PROCESS(p) {
        if(p!=current && p->pid>after && p->pid>1 && p->tss.cr3 && p->vma_table &&
           !(p->flags&(PF_KPROC|PF_SWAPPIN)) && (p->flags&PF_SWAPSAFE) &&
           p->state!=PROC_ZOMBIE && p->state!=PROC_IDLE &&
           (!best || p->pid<best->pid)) best=p;
        p=p->next;
    }
    if(best) best->flags|=PF_SWAPPIN;
    RESTORE_FLAGS(flags); return best;
}
static void swap_unpin(struct proc *p)
{
    unsigned int flags;
    SAVE_FLAGS(flags); CLI(); p->flags&=~PF_SWAPPIN; need_resched=1; RESTORE_FLAGS(flags);
}
/* Directional rotating scan. On reverse traversal, evict high addresses
 * first, rather than pages about to be consumed by the descending reader.
 * No per-frame metadata. Skip whole missing page-table ranges. */
static int swap_scan(struct proc *owner,unsigned int fault,unsigned int ip,unsigned int sp,
                     unsigned int split,int reverse,unsigned int budget,unsigned int *cursor)
{
    struct vma *v; unsigned int a,start,end,pass,done=0,*dir,*table,d,j; int r;
    dir=(unsigned int *)P2V(owner->tss.cr3);
    for(pass=0;pass<2;pass++) {
        for(v=owner->vma_table;v;v=v->next) {
            if(!swap_eligible(v)) continue;
            start=v->start&PAGE_MASK; end=(v->end+PAGE_SIZE-1)&PAGE_MASK;
            if((!pass&&!reverse)||(pass&&reverse)) {
                if(end<=split) continue;
                if(start<split) start=split;
            } else { if(start>=split) continue; if(end>split) end=split; }
            a=reverse?end:start;
            while(reverse?a>start:a<end) {
                if(reverse) a-=PAGE_SIZE;
                d=dir[GET_PGDIR(a)];
                if(!(d&PAGE_PRESENT)) {
                    a=reverse?(a&0xffc00000U):((a&0xffc00000U)+0x00400000U);
                    continue;
                }
                table=(unsigned int *)P2V(d&PAGE_MASK); j=GET_PGTBL(a);
                if(a!=fault && a!=ip && a!=sp) {
                    r=swap_evict_owner(owner,&table[j],table[j]);
                    if(r<0) return -1;
                    if(r) {
                        *cursor=reverse?a:a+PAGE_SIZE;
                        if(++done>=budget || (unsigned int)kstat.free_pages>=swap_low()+SWAP_BATCH) return done;
                    }
                }
                if(!reverse) a+=PAGE_SIZE;
            }
        }
    }
    return done;
}
void perf_swap_reclaim(unsigned int fault,unsigned int ip,unsigned int sp)
{
    struct proc *p; unsigned int after=0,done=0,cursor,*pte,before,target; int r,reverse;
    if(swap_transition || (unsigned int)kstat.free_pages>swap_low()) return;
    before=(unsigned int)kstat.free_pages;
    target=swap_low()+SWAP_BATCH;
    ++swap_cache_passes;
    perf_reclaim_clean_buffers(target);
    if((unsigned int)kstat.free_pages>before)
        swap_cache_frames+=(unsigned int)kstat.free_pages-before;
    if((unsigned int)kstat.free_pages>swap_low()) {
        ++swap_cache_avoided;
        return;
    }
    if(!swap_enabled) return;
    ++swap_reclaim_calls;
    fault&=PAGE_MASK; ip&=PAGE_MASK; sp&=PAGE_MASK;
    /* Prefer parked remote owners when the requester is under pressure.
     * At most one bounded batch total; no lock across unrelated VM work. */
    while((p=swap_pin_next(after))) {
        after=p->pid; cursor=0;
        r=swap_scan(p,~0U,~0U,~0U,0,0,SWAP_BATCH-done,&cursor);
        swap_unpin(p);
        if(r<0) return;
        done+=r;
        if(done>=SWAP_BATCH || (unsigned int)kstat.free_pages>=swap_low()+SWAP_BATCH) return;
    }
    pte=swap_pte(current,fault);
    reverse=pte && PERF_PTE_SWAPPED(*pte) && (swap_scan_pid!=current->pid || fault<=swap_last_fault);
    /* Keep direction on equal/falling addresses; reset cursor when direction
     * or owner changes. Upward accesses use the original forward scan. */
    if(swap_scan_pid!=current->pid || (unsigned int)reverse!=swap_reverse)
        swap_cursor=reverse?PAGE_OFFSET:0;
    swap_scan_pid=current->pid; swap_last_fault=fault; swap_reverse=reverse;
    cursor=swap_cursor;
    r=swap_scan(current,fault,ip,sp,cursor,reverse,SWAP_BATCH-done,&cursor);
    if(swap_scan_pid==current->pid && swap_reverse==(unsigned int)reverse) swap_cursor=cursor;
    if(r<0) return;
    if(!done && !r) ++swap_reclaim_empty;
}

/* A fork can leave several mappings backed by one slot. The drain needs
 * a separate resident frame for each mapping, so count references. */
static unsigned int swap_drain_refs(void)
{
    unsigned int i, j, refs=0;

    for(i=0; i<4; i++)
        for(j=0; j<PAGE_SIZE; j++)
            refs+=swap_refs[i][j];
    return refs;
}

static struct proc *swap_next_drain_owner(__pid_t after)
{
    struct proc *p, *best=0;

    FOR_EACH_PROCESS(p) {
        if(p!=current && p->pid>after && swap_user_dir(p) &&
           (!best || p->pid<best->pid))
            best=p;
        p=p->next;
    }
    return best;
}

/* Scan the address space from a numeric cursor. Reacquire the process
 * after each I/O, since it can exit or replace its mappings while we wait. */
static int swap_drain_owner(__pid_t pid, unsigned int cr3)
{
    const unsigned int limit=(unsigned int)PERF_SWAP_USER_PDES<<22;
    struct proc *owner;
    unsigned int addr=0, *dir, *table, entry, end, reserve;
    int result;

    while(addr<limit && swap_used) {
        owner=pid==current->pid ? current : get_proc_by_pid(pid);
        if(!owner || owner->tss.cr3!=cr3 || !(dir=swap_user_dir(owner)))
            return 0;
        entry=dir[GET_PGDIR(addr)];
        end=(addr & 0xffc00000U)+0x00400000U;
        if((entry & (PAGE_PRESENT|PAGE_USER))!=(PAGE_PRESENT|PAGE_USER)) {
            addr=end;
            continue;
        }
        if(!is_valid_page(entry>>PAGE_SHIFT))
            return -EIO;
        table=(unsigned int *)P2V(entry & PAGE_MASK);
        while(addr<end && !PERF_PTE_SWAPPED(table[GET_PGTBL(addr)]))
            addr+=PAGE_SIZE;
        if(addr==end)
            continue;
        reserve=swap_low()+2U;
        if((unsigned int)kstat.free_pages<reserve)
            perf_reclaim_clean_buffers(reserve);
        if((unsigned int)kstat.free_pages<reserve)
            return -ENOMEM;
        result=swap_restore(owner, addr, swap_owner_vma(owner, addr));
        if(result<0)
            return result;
        addr+=PAGE_SIZE;
    }
    return 0;
}
/* One active backing store, selected by the caller. */
static int swap_path(const char *path)
{
    char *name; int r=malloc_name(path,&name);
    if(r) return r;
    r=strcmp(name,"/dev/hdb1") ? -EINVAL : 0;
#ifndef NATIVE_TEST
    if(!strcmp(name, SWAP_FILE_PATH)) r = 1;
#endif
    kfree((unsigned int)name); return r;
}
int sys_swapon(const char *path,int options)
{
    unsigned int flags; int r, file;
    if(!IS_SUPERUSER) return -EPERM;
    if(options) return -EINVAL;
    if((file=swap_path(path)) < 0) return file;
    SAVE_FLAGS(flags); CLI();
    if(swap_enabled || swap_transition) { RESTORE_FLAGS(flags); return -EBUSY; }
    if(!file && perf_swap_probe_status!=1) { RESTORE_FLAGS(flags); return -ENODEV; }
    swap_transition=1; RESTORE_FLAGS(flags);
    r = 0;
#ifndef NATIVE_TEST
    if(file) {
        struct device *device;
        char filename[] = SWAP_FILE_PATH;
        r = swap_file_prepare(&device, filename);
        if(!r) {
            swap_enable_device(device);
            if(!swap_enabled) swap_file_release();
        }
        if(swap_enabled) printk("swap: /swapfile active (%u extents)\n", swap_extents);
    } else
#endif
        perf_swap_enable();
    SAVE_FLAGS(flags); CLI(); swap_transition=0; RESTORE_FLAGS(flags);
    return r ? r : swap_enabled ? 0 : -ENOMEM;
}
int sys_swapoff(const char *path)
{
    unsigned int flags, i, required, refs, free_before, initial_reads;
    __pid_t after=0, pid;
    struct proc *owner;
    int result;

    if(!IS_SUPERUSER)
        return -EPERM;
    if((result=swap_path(path)) < 0)
        return result;
    SAVE_FLAGS(flags); CLI();
    if(swap_transition || swap_pending) {
        RESTORE_FLAGS(flags);
        printk("perf: swapoff busy: another swap operation is in progress\n");
        return -EBUSY;
    }
    if(!swap_enabled) {
        RESTORE_FLAGS(flags);
        return -EINVAL;
    }
#ifndef NATIVE_TEST
    if((result == 1) != (swap_inode != NULL)) {
        RESTORE_FLAGS(flags);
        return -EINVAL;
    }
#endif
    swap_transition=1;
    RESTORE_FLAGS(flags);

    pid=current->pid;
    refs=swap_used ? swap_drain_refs() : 0;
    initial_reads=swap_ins;
    result=0;
    if(refs) {
        free_before=kstat.free_pages;
        required=refs+swap_low()+2U;
        if(free_before<required)
            perf_reclaim_clean_buffers(required);
        printk("perf: swapoff: %u live references, %u free pages before, %u after cache reclaim, %u required\n",
               refs, free_before, kstat.free_pages, required);
        if((unsigned int)kstat.free_pages<required)
            result=-ENOMEM;
        else
            result=swap_drain_owner(pid, current->tss.cr3);
    }
    while(!result && swap_used && (owner=swap_next_drain_owner(after))) {
        pid=after=owner->pid;
        result=swap_drain_owner(pid, owner->tss.cr3);
    }

    SAVE_FLAGS(flags); CLI();
    if(!result && (swap_used || swap_pending))
        result=-EBUSY;
    if(result) {
        printk("perf: swapoff retained paging (errno %d, last PID %d, %u slots, %u I/O pending)\n",
               -result, pid, swap_used, swap_pending);
        swap_transition=0;
        RESTORE_FLAGS(flags);
        return result;
    }
    swap_enabled=0;
    RESTORE_FLAGS(flags);
    for(i=0; i<4; i++) {
        kfree((unsigned int)swap_refs[i]);
        swap_refs[i]=0;
    }
#ifndef NATIVE_TEST
    swap_file_release();
#endif
    swap_device=0;
    SAVE_FLAGS(flags); CLI();
    swap_transition=0;
    RESTORE_FLAGS(flags);
    if(refs)
        printk("perf: swapoff complete: %u page-ins, no remaining slots\n", swap_ins-initial_reads);
    return 0;
}

#include "swap-audit.inc"
