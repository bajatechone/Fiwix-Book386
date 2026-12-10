/* Book386 virtual 8086 execution. Distributed under the Fiwix License. */
#include <fiwix/asm.h>
#include <fiwix/errno.h>
#include <fiwix/mm.h>
#include <fiwix/process.h>
#include <fiwix/segments.h>
#include <fiwix/string.h>
#include <fiwix/vm86.h>

#define VM86_ARITHMETIC_FLAGS 0x0dd5U
#define VM86_FIXED_FLAGS      0x0202U  /* Hardware IF and reserved bit 1. */

struct vm86_frame {
	struct sigcontext regs;
	/* Additional words pushed by the CPU on a VM86-to-kernel transition. */
	unsigned int es, ds, fs, gs;
};

struct vm86_call {
	struct vm86_state state;
	unsigned int monitor_sp;
	struct seg_desc *ldt;
	unsigned int debug_steps;
};

/* Only live while one CPU is running VM86. IRQ entries return to the
 * monitor's syscall before bottom halves or scheduling are allowed. */
static struct vm86_call *active_call;
int vm86_pm_live;

void vm86_begin(unsigned int monitor_sp)
{
	active_call->monitor_sp = monitor_sp;
	vm86_set_stack(monitor_sp, 1);
	if(active_call->ldt) {
		dos_set_ldt(active_call->ldt, sizeof(struct seg_desc) * VM86_PM_DESCRIPTORS);
		vm86_pm_live = 1;
	}
}

unsigned int vm86_capture(struct sigcontext *regs, unsigned int reason)
{
	struct vm86_frame *frame = (struct vm86_frame *)regs;
	struct vm86_state *state = &active_call->state;
	unsigned int monitor_sp = active_call->monitor_sp;

	state->eax = regs->eax;
	state->ebx = regs->ebx;
	state->ecx = regs->ecx;
	state->edx = regs->edx;
	state->esi = regs->esi;
	state->edi = regs->edi;
	state->ebp = regs->ebp;
	state->eip = vm86_pm_live ? regs->eip : regs->eip & 0xffff;
	state->esp = regs->oldesp;
	state->eflags = (regs->eflags & VM86_ARITHMETIC_FLAGS) | 2;
	state->cs = regs->cs;
	state->ss = regs->oldss;
	state->ds = vm86_pm_live ? regs->ds : frame->ds;
	state->es = vm86_pm_live ? regs->es : frame->es;
	state->fs = vm86_pm_live ? regs->fs : frame->fs;
	state->gs = vm86_pm_live ? regs->gs : frame->gs;
	state->reason = reason;
	state->error = reason == 0x80 ? 0 : regs->err;
	state->fault_address = 0;
	if(reason == 14) {
		__asm__ volatile("movl %%cr2, %0" : "=r"(state->fault_address));
	}

	vm86_set_stack(current->tss.esp0, 0);
	if(vm86_pm_live) {
		dos_set_ldt(NULL, 0);
		vm86_pm_live = 0;
	}
	active_call = NULL;
	return monitor_sp;
}

/* While the monitor shadows a cleared IF, only flags instructions need
 * the monitor's attention at a TF trap. Keep the LDT installed for the
 * other steps. Do not fault in a user page on this interrupt stack. */
int vm86_debug_resume(const struct sigcontext *regs)
{
	const struct seg_desc *code;
	const unsigned int *directory, *table;
	unsigned int addr, base, limit, pde, dr6, count;
	const volatile unsigned char *insn;
	const unsigned int present = PAGE_PRESENT | PAGE_USER;

	if(!vm86_pm_live || !active_call->debug_steps ||
	   !(regs->eflags & VM86_EFLAGS_TF) ||
	   (regs->cs & 7) != 7 || (regs->cs >> 3) >= VM86_PM_DESCRIPTORS)
		return 0;
	__asm__ volatile("movl %%dr6, %0" : "=r"(dr6));
	if((dr6 & 0xe00f) != 0x4000) return 0;
	code = &active_call->ldt[regs->cs >> 3];
	base = (code->sd_hibase << 24) | code->sd_lobase;
	limit = (code->sd_hilimit << 16) | code->sd_lolimit;
	if(code->sd_hiflags & SD_PAGE4KB) limit = (limit << 12) | 0xfff;
	if(regs->eip > limit || base >= PAGE_OFFSET || regs->eip >= PAGE_OFFSET - base)
		return 0;

	addr = base + regs->eip;
	directory = (const unsigned int *)P2V(current->tss.cr3);
	pde = directory[GET_PGDIR(addr)];
	if((pde & (present | 0x80)) != present) return 0;
	table = (const unsigned int *)P2V(pde & PAGE_MASK);
	if((table[GET_PGTBL(addr)] & present) != present) return 0;

	insn = (const volatile unsigned char *)addr;
	count = MIN(15U, PAGE_SIZE - (addr & (PAGE_SIZE - 1)));
	count = MIN(count, limit - regs->eip + 1);
	while(count--) {
		switch(*insn++) {
			case 0x26: case 0x2e: case 0x36: case 0x3e: case 0x64: case 0x65:
			case 0x66: case 0x67: case 0xf2: case 0xf3: continue;
			case 0x9c: case 0x9d: case 0xcf: return 0;
			default:
				active_call->debug_steps--;
				return 1;
		}
	}
	return 0;
}

static int build_ldt(struct seg_desc *ldt, const struct vm86_pm_descriptor *descs)
{
	unsigned int i;

	for(i = 0; i < VM86_PM_DESCRIPTORS; i++) {
		unsigned int flags = descs[i].flags, base = descs[i].base, limit = descs[i].limit;
		unsigned int granularity = 0;
		if(flags & ~(VM86_PM_PRESENT | VM86_PM_CODE | VM86_PM_WRITE | VM86_PM_DEFAULT32))
			return -EINVAL;
		if(!(flags & VM86_PM_PRESENT)) continue;
		if(base >= PAGE_OFFSET || limit >= PAGE_OFFSET - base) return -EINVAL;
		if(limit > 0xfffff) {
			if((limit & 0xfff) != 0xfff) return -EINVAL;
			granularity = SD_PAGE4KB;
			limit >>= 12;
		}
		ldt[i].sd_lolimit = limit & 0xffff;
		ldt[i].sd_hilimit = limit >> 16;
		ldt[i].sd_lobase = base & 0xffffff;
		ldt[i].sd_hibase = base >> 24;
		ldt[i].sd_loflags = SD_PRESENT | SD_DPL3 | SD_CD;
		if(flags & VM86_PM_CODE) ldt[i].sd_loflags |= SD_CODE;
		else if(flags & VM86_PM_WRITE) ldt[i].sd_loflags |= SD_DATA;
		ldt[i].sd_hiflags = granularity | (flags & VM86_PM_DEFAULT32 ? SD_OPSIZE32 : 0);
	}
	return 0;
}

static int descriptor_flags(const struct vm86_pm_descriptor *descs, unsigned short selector)
{
	if((selector & 7) != 7 || (selector >> 3) >= VM86_PM_DESCRIPTORS) return 0;
	return descs[selector >> 3].flags;
}

static int prepare_pm(struct vm86_frame *frame, const struct vm86_state *state,
		      const struct vm86_pm_descriptor *descs)
{
	const unsigned short data[] = {state->ds, state->es, state->fs, state->gs};
	unsigned int i;
	int code = descriptor_flags(descs, state->cs);
	int stack = descriptor_flags(descs, state->ss);
	if((code & (VM86_PM_PRESENT | VM86_PM_CODE)) != (VM86_PM_PRESENT | VM86_PM_CODE) ||
	   (stack & (VM86_PM_PRESENT | VM86_PM_CODE | VM86_PM_WRITE)) !=
		     (VM86_PM_PRESENT | VM86_PM_WRITE) ||
	   state->eip > descs[state->cs >> 3].limit) return -EINVAL;

	for(i = 0; i < sizeof(data) / sizeof(*data); i++) {
		if(data[i] && !(descriptor_flags(descs, data[i]) & VM86_PM_PRESENT))
			return -EINVAL;
	}
	frame->regs.eip = state->eip;
	frame->regs.eflags &= ~VM86_EFLAGS_VM;
	frame->regs.eflags |= state->eflags & VM86_EFLAGS_TF;
	frame->regs.ds = state->ds;
	frame->regs.es = state->es;
	frame->regs.fs = state->fs;
	frame->regs.gs = state->gs;
	return 0;
}

int sys_vm86(unsigned int function, struct vm86_state *user_state)
{
	struct vm86_frame frame;
	struct seg_desc ldt[VM86_PM_DESCRIPTORS];
	struct vm86_call call;
	struct vm86_state *state = &call.state;
	unsigned int flags;
	int error;

	/* This command uses the Fiwix monitor ABI, not Linux vm86plus. */
	if(function != VM86_RUN && function != VM86_RUN_PM) return -ENOSYS;
	unsigned int size = function == VM86_RUN ? sizeof(*state) : sizeof(struct vm86_pm_state);
	if((error = check_user_area(VERIFY_READ, user_state, size)) ||
	   (error = check_user_area(VERIFY_WRITE, user_state, sizeof(*state)))) {
		return error;
	}
	memcpy_b(state, user_state, sizeof(*state));
	memset_b(&frame, 0, sizeof(frame));

	frame.regs.eax = state->eax;
	frame.regs.ebx = state->ebx;
	frame.regs.ecx = state->ecx;
	frame.regs.edx = state->edx;
	frame.regs.esi = state->esi;
	frame.regs.edi = state->edi;
	frame.regs.ebp = state->ebp;
	frame.regs.eip = state->eip & 0xffff;
	frame.regs.oldesp = state->esp;
	frame.regs.eflags = (state->eflags & VM86_ARITHMETIC_FLAGS) |
			   VM86_FIXED_FLAGS | VM86_EFLAGS_VM;
	frame.regs.cs = state->cs;
	frame.regs.oldss = state->ss;
	frame.regs.ds = frame.regs.es = KERNEL_DS;
	frame.ds = state->ds;
	frame.es = state->es;
	frame.fs = state->fs;
	frame.gs = state->gs;
	call.ldt = NULL;
	call.debug_steps = 0;

	if(function == VM86_RUN_PM) {
		struct vm86_pm_descriptor descs[VM86_PM_DESCRIPTORS];
		memcpy_b(descs, ((struct vm86_pm_state *)user_state)->descriptors, sizeof(descs));
		memset_b(ldt, 0, sizeof(ldt));
		if((error = build_ldt(ldt, descs)) || (error = prepare_pm(&frame, state, descs)))
			return error;
		call.ldt = ldt;
		if(state->eflags & VM86_PM_BATCH_TF) call.debug_steps = 256;
	}

	SAVE_FLAGS(flags);
	CLI();
	active_call = &call;
	vm86_enter(&frame);
	RESTORE_FLAGS(flags);

	memcpy_b(user_state, state, sizeof(*state));
	return 0;
}
