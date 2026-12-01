# fiwix/net/Makefile
#
# Copyright 2023, Jordi Sanfeliu. All rights reserved.
# Distributed under the terms of the Fiwix License.
#

.c.o:
	$(CC) $(CFLAGS) -c -o $@ $<

OBJS = domains.o socket.o packet.o core.o unix.o ipv4.o route.o

all:	$(OBJS)
	@for n in $(NETDIRS) ; do (cd $$n ; $(MAKE)) || exit ; done

clean:
	@for n in $(NETDIRS) ; do \
		if [ -f $$n/Filelists.mk ]; then (cd $$n ; $(MAKE) clean) || exit ; fi ; \
	done
	rm -f *.o
	rm -rf lwip-STABLE*

