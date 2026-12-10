#ifndef BOOK386_DOS_EMS_H
#define BOOK386_DOS_EMS_H

struct vm86_state;
void dos_ems_interrupt(struct vm86_state *cpu, volatile unsigned char *memory);

#endif
