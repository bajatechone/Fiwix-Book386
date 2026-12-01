/* On-demand ownership audit. Reuse the procfs output page as scratch for
 * four groups of 4096 slot counters; no permanent audit buffer. IRQs are
 * excluded only during the snapshot, never during output formatting or I/O.
 * No live slot reference count is modified by this audit. */
struct swap_audit_owner { unsigned int pid, refs; };
struct swap_audit_result {
    unsigned int live, allocated, mismatches, invalid, busy, enabled, used, owners;
    struct swap_audit_owner owner[NR_PROCS];
};
static void swap_audit_scan(unsigned char *scratch, struct swap_audit_result *a)
{
    struct proc *p; unsigned int flags,g,d,j,e,s,n,pc,*dir,*tbl,actual;
    unsigned char *r;
    memset_b(a,0,sizeof(*a));
    SAVE_FLAGS(flags); CLI();
    a->enabled=swap_enabled; a->used=swap_used;
    if(!swap_enabled || swap_pending || swap_transition) {
        a->busy=swap_pending || swap_transition;
        RESTORE_FLAGS(flags); return;
    }
    for(g=0;g<4;g++) {
        memset_b(scratch,0,PAGE_SIZE);
        n=0;
        FOR_EACH_PROCESS(p) {
            pc=0;
            if((dir=swap_user_dir(p))) {
                for(d=0;d<PERF_SWAP_USER_PDES;d++) {
                    e=dir[d];
                    if((e&(PAGE_PRESENT|PAGE_USER))!=(PAGE_PRESENT|PAGE_USER)) continue;
                    if(!is_valid_page(e>>PAGE_SHIFT)) { if(!g) ++a->invalid; continue; }
                    tbl=(unsigned int *)P2V(e&PAGE_MASK);
                    for(j=0;j<PT_ENTRIES;j++) {
                        e=tbl[j];
                        if(!PERF_PTE_SWAPPED(e)) continue;
                        s=e>>PAGE_SHIFT;
                        if(!swap_ref(s)) { if(!g) ++a->invalid; continue; }
                        if((s>>12)!=g) continue;
                        ++pc; ++a->live;
                        if(scratch[s&4095U]==255) ++a->invalid;
                        else ++scratch[s&4095U];
                    }
                }
                if(n<NR_PROCS) {
                    if(!g) { a->owner[n].pid=p->pid; a->owner[n].refs=0; }
                    a->owner[n].refs+=pc; ++n;
                } else ++a->invalid;
            }
            p=p->next;
        }
        a->owners=n;
        for(j=0;j<PAGE_SIZE;j++) {
            s=g*PAGE_SIZE+j; r=swap_ref(s); actual=r?*r:0;
            if(actual) ++a->allocated;
            if(actual!=scratch[j]) ++a->mismatches;
        }
    }
    if(a->allocated!=a->used) ++a->invalid;
    RESTORE_FLAGS(flags);
}
int perf_swap_audit(char *buffer)
{
    struct swap_audit_result a; unsigned int i; int n=0;
    swap_audit_scan((unsigned char *)buffer,&a);
    n+=sprintk(buffer+n,"SwapAudit: %s\n",a.busy?"BUSY":!a.enabled?"DISABLED":(a.invalid||a.mismatches)?"FAIL":"PASS");
    n+=sprintk(buffer+n,"SwapLivePTEs: %u\nSwapAllocatedSlots: %u\nSwapUsedSlots: %u\nSwapSlotMismatches: %u\nSwapInvalidEntries: %u\nSwapExitPurged: %u\n",a.live,a.allocated,a.used,a.mismatches,a.invalid,swap_exit_purged);
    for(i=0;i<a.owners;i++) if(a.owner[i].refs)
        n+=sprintk(buffer+n,"PID %u: %u swapped PTEs\n",a.owner[i].pid,a.owner[i].refs);
    return n;
}
/* release_binary has destroyed the old address space's VMAs. Any leftover
 * swap entries can no longer be reached by that image. Release only those
 * entries; never discard a live process's pages or a resident mapping. */
void perf_swap_purge_current(void)
{
    unsigned int *dir,*tbl,d,j,e,removed,flags;
    if(!swap_enabled || !swap_used || !(dir=swap_user_dir(current))) return;
    SAVE_FLAGS(flags); CLI();
    for(d=0;d<PERF_SWAP_USER_PDES;d++) {
        e=dir[d];
        if((e&(PAGE_PRESENT|PAGE_USER))!=(PAGE_PRESENT|PAGE_USER)) continue;
        if(!is_valid_page(e>>PAGE_SHIFT)) continue;
        tbl=(unsigned int *)P2V(e&PAGE_MASK); removed=0;
        for(j=0;j<PT_ENTRIES;j++) if(PERF_PTE_SWAPPED(tbl[j])) {
            e=tbl[j]; tbl[j]=0; perf_swap_put(e); ++removed;
        }
        if(!removed) continue;
        swap_exit_purged+=removed;
        for(j=0;j<PT_ENTRIES;j++) if(tbl[j]) break;
        if(j==PT_ENTRIES) { dir[d]=0; kfree((unsigned int)tbl); current->rss--; }
    }
    RESTORE_FLAGS(flags);
}
