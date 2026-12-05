# fiwix/mm/Makefile
#
# Copyright 2018-2022, Jordi Sanfeliu. All rights reserved.
# Distributed under the terms of the Fiwix License.
#

.c.o:
	$(CC) $(CFLAGS) -c -o $@ $<

OBJS = bios_map.o buddy_low.o memory.o page.o alloc.o fault.o mmap.o swapper.o

all:	$(OBJS)

swapper.o: swap-file.inc swap-paging.inc swap-probe.inc swap-slots.inc swap-audit.inc

clean:
	rm -f *.o

