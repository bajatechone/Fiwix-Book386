# Stage the compact V20 core without the native port-I/O backend.
GFX_CC = $(CROSS_COMPILE)gcc
GFX_LD = $(CROSS_COMPILE)ld
GFX_FLAGS = -m32 -march=i386 -std=gnu99 -O2 -Wall -Wextra -Werror \
            -ffreestanding -fno-pic -fno-pie -fno-stack-protector \
            -fcf-protection=none -DP_SLOTS=4 -DP_CACHE_MAX=16
OBJS = compositor.o console_plan.o damage.o gfx2d.o pipeline.o pages.o \
       cursor.o aperture.o hwprofile.o hwbridge.o gfxabi.o scheduler.o \
       fiwix_adapter.o perf.o
HEADERS = $(wildcard *.h) primitives.inc

.PHONY: all clean
all: book386gfx.o
ifeq ($(BOOK386_GFX_V20_FB),1)
all: fbcon_v20.o
endif

book386gfx.o: $(OBJS)
	$(GFX_LD) -m elf_i386 -r -o $@ $^

$(OBJS) fbcon_v20.o: %.o: %.c $(HEADERS) Makefile
	$(GFX_CC) $(GFX_FLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) book386gfx.o fbcon_v20.o
