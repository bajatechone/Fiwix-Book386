/* Exercise the VM86 monitor ABI on a Book386 guest. */
#include <fiwix/types.h>
#include <fiwix/errno.h>
#include <fiwix/mman.h>
#include <fiwix/unistd.h>
#include <fiwix/vm86.h>

#define GUEST_MEMORY 0x10000
#define GUEST_SEGMENT (GUEST_MEMORY >> 4)

static int sys(int number, int a, int b, int c)
{
	int result;
	__asm__ volatile("int $0x80" : "=a"(result)
			 : "0"(number), "b"(a), "c"(b), "d"(c) : "memory", "cc");
	return result;
}

static void finish(const char *message, int status)
{
	int length = 0;
	while(message[length]) length++;
	sys(SYS_write, 1, (int)message, length);
	sys(SYS_exit, status, 0, 0);
}

static int run(struct vm86_state *state)
{
	int result;
	do {
		result = sys(SYS_vm86, VM86_RUN, (int)state, 0);
	} while(!result && state->reason == VM86_HOST_IRQ);
	return result;
}

static int protected_probe(volatile unsigned char *memory)
{
	/* mov eax,0x12345678; mov [0x200],eax; int 0x80; cli */
	const unsigned char code[] = {
		0xb8, 0x78, 0x56, 0x34, 0x12, 0xa3, 0x00, 0x02, 0x00, 0x00,
		0xcd, 0x80, 0xfa
	};
	static struct vm86_pm_state pm;
	for(unsigned int i = 0; i < sizeof(code); i++) memory[i] = code[i];
	pm.descriptors[0] = (struct vm86_pm_descriptor){
		GUEST_MEMORY, 4095, VM86_PM_PRESENT | VM86_PM_CODE | VM86_PM_DEFAULT32
	};
	pm.descriptors[1] = (struct vm86_pm_descriptor){
		GUEST_MEMORY, 4095, VM86_PM_PRESENT | VM86_PM_WRITE | VM86_PM_DEFAULT32
	};
	pm.state.cs = VM86_PM_SELECTOR(0);
	pm.state.ds = pm.state.es = pm.state.ss = VM86_PM_SELECTOR(1);
	pm.state.esp = 4092;
	pm.state.eflags = 0x3000;
	int result;
	do {
		result = sys(SYS_vm86, VM86_RUN_PM, (int)&pm, 0);
	} while(!result && pm.state.reason == VM86_HOST_IRQ);
	if(result || pm.state.reason != 0x80 || pm.state.eip != 12 ||
	   pm.state.eax != 0x12345678 || memory[0x200] != 0x78 ||
	   memory[0x203] != 0x12 || pm.state.ds != VM86_PM_SELECTOR(1))
		return -1;

	do {
		result = sys(SYS_vm86, VM86_RUN_PM, (int)&pm, 0);
	} while(!result && pm.state.reason == VM86_HOST_IRQ);
	if(result || pm.state.reason != 13 || pm.state.eip != 12) return -1;

	/* NOPs batch, but a prefixed POPF must be returned before execution. */
	memory[0x20] = memory[0x21] = memory[0x22] = 0x90;
	memory[0x23] = 0x66;
	memory[0x24] = 0x9d;
	pm.state.eip = 0x20;
	do {
		pm.state.eflags |= VM86_EFLAGS_TF | VM86_PM_BATCH_TF;
		result = sys(SYS_vm86, VM86_RUN_PM, (int)&pm, 0);
	} while(!result && pm.state.reason == VM86_HOST_IRQ && pm.state.eip < 0x23);
	if(result || (pm.state.reason != 1 && pm.state.reason != VM86_HOST_IRQ) ||
	   pm.state.eip != 0x23 || pm.state.esp != 4092) return -1;

	pm.state.cs = 0x1b; /* A DOS client must select its code from the LDT. */
	return sys(SYS_vm86, VM86_RUN_PM, (int)&pm, 0) == -EINVAL ? 0 : -1;
}

int entry(void)
{
	/* mov ax,0x4321; mov [0x100],ax; in al,0x80; int 0x80; hlt */
	static const unsigned char code[] = {
		0xb8, 0x21, 0x43, 0xa3, 0x00, 0x01, 0xe4, 0x80, 0xcd, 0x80, 0xf4,
		0xeb, 0xfe, /* jmp $; wait for a host IRQ */
	};
	struct mmap mapping = {
		GUEST_MEMORY, 4096, PROT_READ | PROT_WRITE | PROT_EXEC,
		MAP_FIXED | MAP_PRIVATE | MAP_ANONYMOUS, -1, 0
	};
	struct vm86_state state = {
		.cs = GUEST_SEGMENT, .ss = GUEST_SEGMENT, .ds = GUEST_SEGMENT,
		.es = 0x4567, .fs = 0x51f0, .gs = 0x1234, .esp = 4094,
		.eflags = 0x3000, /* IOPL must not reach VM86 execution. */
	};
	volatile unsigned char *memory = (volatile unsigned char *)GUEST_MEMORY;

	if(sys(SYS_old_mmap, (int)&mapping, 0, 0) != GUEST_MEMORY)
		finish("FAIL vm86 guest mapping\n", 1);
	for(unsigned int i = 0; i < sizeof(code); i++) memory[i] = code[i];
	/* When started as root, verify VM86 cannot use the monitor's I/O grant. */
	if(!sys(SYS_geteuid, 0, 0, 0) && sys(SYS_ioperm, 0x80, 1, 1))
		finish("FAIL vm86 monitor ioperm\n", 1);
	if(run(&state) || state.reason != 13 || state.eip != 6 ||
	   (state.eax & 0xffff) != 0x4321 || memory[0x100] != 0x21 ||
	   memory[0x101] != 0x43 || state.es != 0x4567 || state.fs != 0x51f0 ||
	   state.gs != 0x1234 || (state.eflags & 0x3000))
		finish("FAIL vm86 registers or I/O trap\n", 1);
	state.eip += 2;
	if(run(&state) || state.reason != 13 || state.eip != 8)
		finish("FAIL vm86 interrupt trap\n", 1);
	state.eip += 2;
	if(run(&state) || state.reason != 13 || state.eip != 10)
		finish("FAIL vm86 HLT trap\n", 1);
	state.eip++;
	if(sys(SYS_vm86, VM86_RUN, (int)&state, 0) ||
	   state.reason != VM86_HOST_IRQ || state.eip != 11)
		finish("FAIL vm86 IRQ exit\n", 1);
	state.cs = 0x5000;
	state.eip = 0;
	if(run(&state) || state.reason != 14 || state.fault_address != 0x50000)
		finish("FAIL vm86 page fault exit\n", 1);
	if(sys(SYS_getpid, 0, 0, 0) < 1)
		finish("FAIL vm86 protected-mode return\n", 1);
	if(protected_probe(memory))
		finish("FAIL vm86 protected client trap or descriptor validation\n", 1);
	finish("PASS vm86 real and protected clients\n", 0);
	return 0;
}
