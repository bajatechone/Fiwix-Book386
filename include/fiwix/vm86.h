/* Book386 virtual 8086 monitor interface. Distributed under the Fiwix License. */
#ifndef _FIWIX_VM86_H
#define _FIWIX_VM86_H

#define VM86_EFLAGS_VM  0x20000
#define VM86_HOST_IRQ   0x100
#define VM86_RUN        0x38600
#define VM86_RUN_PM     0x38601
#define VM86_EFLAGS_TF  0x00000100
/* VM86_RUN_PM input only: batch TF steps up to an instruction that uses IF. */
#define VM86_PM_BATCH_TF 0x80000000U

#ifndef ASM_FILE
/* Monitor-supplied CPU state. VM86_RUN truncates IP to 16 bits.
 * IF, IOPL and the virtual interrupt state are owned by the monitor/kernel;
 * the hardware IF is always enabled and I/O instructions always trap.
 * On return, reason is the CPU exception number or VM86_HOST_IRQ. */
struct vm86_state {
	unsigned int eax, ebx, ecx, edx, esi, edi, ebp;
	unsigned int eip, esp, eflags;
	unsigned short cs, ss, ds, es, fs, gs;
	unsigned int reason, error, fault_address;
};

#define VM86_PM_DESCRIPTORS 32
#define VM86_PM_PRESENT     1
#define VM86_PM_CODE        2
#define VM86_PM_WRITE       4
#define VM86_PM_DEFAULT32   8
#define VM86_PM_SELECTOR(index) (((index) << 3) | 7)

/* Protected-mode clients use monitor-defined ring-three LDT selectors.
 * The descriptor limit is inclusive; limits over 1 MiB must end in 0xfff. */
struct vm86_pm_descriptor {
	unsigned int base, limit, flags;
};

struct vm86_pm_state {
	struct vm86_state state;
	struct vm86_pm_descriptor descriptors[VM86_PM_DESCRIPTORS];
};

#ifdef __KERNEL__
struct sigcontext;
int sys_vm86(unsigned int, struct vm86_state *);
void vm86_enter(void *);
void vm86_set_stack(unsigned int, int);
unsigned int vm86_capture(struct sigcontext *, unsigned int);
int vm86_debug_resume(const struct sigcontext *);
void vm86_begin(unsigned int);
#endif
#endif
#endif
