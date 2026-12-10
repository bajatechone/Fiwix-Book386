# fiwix/kernel/Makefile
#
# Copyright 2018-2022, Jordi Sanfeliu. All rights reserved.
# Distributed under the terms of the Fiwix License.
#

.S.o:
	$(CC) $(CONFFLAGS) -traditional -I$(INCLUDE) -c -o $@ $<
.c.o:
	$(CC) $(CFLAGS) -c -o $@ $<

OBJS = boot.o core386.o main.o init.o gdt.o idt.o kexec.o syscalls.o pic.o \
       pit.o irq.o traps.o cpu.o cmos.o timer.o sched.o sleep.o signal.o \
       process.o multiboot.o compat386.o vm86.o

OBJS += runtime386.o

all:	$(OBJS)

runtime386.o: runtime386.c
	$(CC) $(CFLAGS) -fno-stack-protector -fcf-protection=none -msoft-float -c -o $@ $<

core386.o: $(FIWIX_INCLUDE)/covox.h $(FIWIX_INCLUDE)/vm86.h

compat386.o: math387.inc

clean:
	rm -f *.o
