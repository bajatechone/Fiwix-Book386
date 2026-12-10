#ifndef BOOK386_DOS_DPMI_H
#define BOOK386_DOS_DPMI_H

#include <fiwix/vm86.h>

#define DOS_DPMI_ENTRY 0x600
#define DOS_DPMI_RETURN 0x640
#define DOS_DPMI_PSP_RETURN 0x644
#define DOS_DPMI_STUB_BASE 0x800

extern struct vm86_pm_state dos_pm;
extern int dos_pm_active;

struct dos_pm_vector {
    unsigned int offset;
    unsigned short selector;
};

/* DPMI function 0300h register structure. */
struct dos_real_call {
    unsigned int edi, esi, ebp, reserved, ebx, edx, ecx, eax;
    unsigned short flags, es, ds, fs, gs, ip, cs, sp, ss;
} __attribute__((packed));

int dos_dpmi_start(struct vm86_state *cpu, unsigned short psp, unsigned short bios);
void dos_dpmi_stop(void);
int dos_dpmi_interrupt(struct vm86_state *cpu);
unsigned int dos_dpmi_address(unsigned short selector, unsigned int offset, unsigned int width);
int dos_dpmi_wide(unsigned short selector);
int dos_dpmi_client32(void);
int dos_dpmi_fault(unsigned int address);
struct dos_pm_vector dos_dpmi_vector(unsigned int interrupt);
struct dos_pm_vector dos_dpmi_default_vector(unsigned int interrupt);
struct dos_real_call *dos_dpmi_real_call(struct vm86_state *cpu);
unsigned int dos_dpmi_dos_call(struct vm86_state *cpu, struct dos_real_call *regs);
void dos_dpmi_dos_result(struct vm86_state *cpu, const struct dos_real_call *regs,
			 unsigned int selector);

#endif
