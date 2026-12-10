# fiwix/Makefile
#
# Copyright 2018-2022, Jordi Sanfeliu. All rights reserved.
# Distributed under the terms of the Fiwix License.
#

TOPDIR := $(CURDIR)
INCLUDE = $(TOPDIR)/include
FIWIX_INCLUDE = $(TOPDIR)/include/fiwix
LWIP_INCLUDE = $(TOPDIR)/net/lwip/include
LWIP_STABLE_RELEASE := $(TOPDIR)/lwip-STABLE-2_2_1_RELEASE.tar.gz

ARCH = -m32
CPU = -march=i386
LANG = -std=c89

# Default to the configuration validated on the 386SX guest in 86Box.
CONFFLAGS ?= -DCONFIG_NE2000 -DCONFIG_386_COMPAT -DCONFIG_MATH_EMULATION \
             -DCONFIG_MATH_NO_BRIDGE -DCONFIG_MATH_SIGNAL_CONTEXT -DCONFIG_MATH_TRANSCENDENTAL
MATH_EMULATION := $(filter -DCONFIG_MATH_EMULATION -DCONFIG_MATH_EMULATION=%,$(CONFFLAGS))
SOFTFLOAT_DIR := softfloat/build/Linux-386-GCC
SOFTFLOAT_FLAGS := -DSOFTFLOAT_ROUND_ODD -DINLINE_LEVEL=5 -DSOFTFLOAT_FAST_DIV32TO16 \
                   -DSOFTFLOAT_FAST_DIV64TO32 -m32 -march=i386 -std=gnu99 -ffreestanding \
                   -fno-pie -fno-stack-protector -fcf-protection=none -msoft-float -mno-sse -mno-mmx

# CCEXE can be overridden at the command line. For example: make CCEXE="tcc"
# To use tcc see docs/tcc.txt
CCEXE=gcc

CC = $(CROSS_COMPILE)$(CCEXE) $(ARCH) $(CPU) $(LANG) -D__KERNEL__ $(CONFFLAGS) #-D__DEBUG__
CFLAGS = -I$(INCLUDE) -I$(LWIP_INCLUDE) -I$(FIWIX_INCLUDE) -O2 -fno-pie -fno-common -ffreestanding -Wall -Wstrict-prototypes #-Wextra -Wno-unused-parameter

ifeq ($(CCEXE),gcc)
LD = $(CROSS_COMPILE)ld
CPP = $(CROSS_COMPILE)cpp -P -I$(INCLUDE)
CFLAGS += -fno-stack-protector -fcf-protection=none
ifeq ($(MATH_EMULATION),)
LIBGCC := -L$(shell dirname $(shell $(CC) -print-libgcc-file-name)) -lgcc
endif
LDFLAGS = -m elf_i386
endif

ifeq ($(CCEXE),tcc)
LD = $(CROSS_COMPILE)$(CCEXE) $(ARCH)
LDFLAGS = -static -nostdlib -nostdinc
# If you define CONFIG_VM_SPLIT22 this should be 0x80100000: make CCEXE="tcc" TEXTADDR="0x80100000"
TEXTADDR = 0xC0100000
endif


DIRS =	kernel \
	kernel/syscalls \
	mm \
	fs \
	drivers/char \
	drivers/block \
	drivers/net \
	drivers/pci \
	drivers/video \
	net \
	lib

OBJS = 	kernel/*.o \
	kernel/syscalls/*.o \
	mm/*.o \
	fs/*.o \
	fs/devpts/*.o \
	fs/ext2/*.o \
	fs/iso9660/*.o \
	fs/minix/*.o \
	fs/pipefs/*.o \
	fs/procfs/*.o \
	fs/sockfs/*.o \
	drivers/char/*.o \
	drivers/block/*.o \
	drivers/net/*.o \
	drivers/pci/*.o \
	drivers/video/*.o \
	net/*.o \
	lib/*.o

# Link the experimental V20 core only when explicitly requested.
# The existing console owns the device. There is no V20 runtime switch.
BOOK386_GFX_V20 ?= 0
BOOK386_GFX_V20_FB ?= 0
ifeq ($(BOOK386_GFX_V20_FB),1)
ifneq ($(BOOK386_GFX_V20),1)
$(error BOOK386_GFX_V20_FB=1 requires BOOK386_GFX_V20=1)
endif
endif
BOOK386_GFX_DIR := drivers/video/book386gfx
BOOK386_86BOX_DIR := build/emulators/86box/7.0-dev
BOOK386_QEMU_DIR := build/emulators/qemu
PROFILE ?= book386
VIDEO ?= std
BOOK386_VM_DIR_DEFAULT = $(or $(VM_DIR),build/images/preview)
IMAGE ?= $(BOOK386_VM_DIR_DEFAULT)/FiwixOS-Book386.raw
ifeq ($(BOOK386_GFX_V20),1)
ifneq ($(CCEXE),gcc)
$(error BOOK386_GFX_V20=1 requires CCEXE=gcc)
endif
DIRS += $(BOOK386_GFX_DIR)
OBJS += $(BOOK386_GFX_DIR)/book386gfx.o
ifeq ($(BOOK386_GFX_V20_FB),1)
OBJS += $(BOOK386_GFX_DIR)/fbcon_v20.o
endif
endif

NETOBJ =
NETDIRS =
NETWORK := $(shell grep CONFIG_NET include/fiwix/config.h)
NETWORK2 := $(shell test -f include/fiwix/custom_config.h && grep CONFIG_NET include/fiwix/custom_config.h)
ifeq ($(NETWORK), \#define CONFIG_NET)
	NETOBJ=net/lwip/liblwip.a
	NETDIRS=lwip
endif
ifeq ($(NETWORK2), \#define CONFIG_NET)
	NETOBJ=net/lwip/liblwip.a
	NETDIRS=lwip
endif
ifeq ($(NETWORK2), \#undef CONFIG_NET)
	NETOBJ=
	NETDIRS=
endif
OBJS += $(NETOBJ)
ifneq ($(MATH_EMULATION),)
OBJS += $(SOFTFLOAT_DIR)/softfloat.a
SOFTFLOAT_TARGET := book386-softfloat
endif

export CC LD CFLAGS LDFLAGS INCLUDE FIWIX_INCLUDE LWIP_STABLE_RELEASE NETDIRS BOOK386_GFX_V20_FB

all: $(SOFTFLOAT_TARGET)
	@echo "#define UTS_VERSION \"$$(date -u)\"" > include/fiwix/version.h
ifneq ($(NETDIRS),)
	@test -f net/lwip/Filelists.mk || tar -C net -zxf $(LWIP_STABLE_RELEASE)
endif
	@for n in $(DIRS) ; do (cd $$n ; $(MAKE)) || exit ; done
ifeq ($(CCEXE),gcc)
	@set -e; script=$$(mktemp); trap 'rm -f "$$script"' EXIT; \
	$(CPP) $(CONFFLAGS) fiwix.ld > "$$script"; \
	$(LD) -N -T "$$script" $(LDFLAGS) $(OBJS) $(LIBGCC) -o fiwix
	nm fiwix | sort | gzip -9c > System.map.gz
endif
ifeq ($(CCEXE),tcc)
	$(LD) -Wl,-Ttext=$(TEXTADDR) $(LDFLAGS) $(OBJS) -o fiwix
endif

.PHONY: all clean book386-softfloat guest-tests book386-tests host-tests packages package-mpg123 package-dos check check-isa
.PHONY: install-86box build-86box run-86box install-qemu build-qemu run-qemu
.PHONY: prepare-image prepare-image-vbe
.PHONY: prepare-preview prepare-preview-vbe preview-86box preview-86box-vbe preview-qemu
.PHONY: prepare-preview-qemu-gd5428 preview-qemu-gd5428

book386-softfloat:
	$(MAKE) -C $(SOFTFLOAT_DIR) CC=$(CROSS_COMPILE)gcc AR=$(CROSS_COMPILE)ar SOFTFLOAT_OPTS='$(SOFTFLOAT_FLAGS)'

guest-tests:
	bash tools/book386/build-guest-tests.sh build/book386-tests

book386-tests: guest-tests

packages:
	bash tools/book386/build-packages.sh build/packages

package-mpg123:
	env -u CC -u LD -u CFLAGS -u LDFLAGS \
		bash tools/book386/build-packages.sh build/packages mpg123

package-dos:
	bash tools/book386/build-packages.sh build/packages dos

prepare-image prepare-image-vbe prepare-preview-vbe prepare-preview-qemu-gd5428: prepare-preview

prepare-preview: export BOOK386_VM_DIR := $(BOOK386_VM_DIR_DEFAULT)
prepare-preview:
	test -e "$$BOOK386_VM_DIR" || $(MAKE) $(if $(filter -j%,$(MAKEFLAGS)),,-j"$$(nproc)") all
	python3 -B tools/book386/prepare-image.py "$$BOOK386_VM_DIR"

preview-86box-vbe preview-qemu-gd5428: private VIDEO := gd5428

preview-86box preview-86box-vbe: prepare-preview
	$(MAKE) run-86box VM_DIR="$(BOOK386_VM_DIR_DEFAULT)" PROFILE=book386 VIDEO="$(VIDEO)"

preview-qemu preview-qemu-gd5428: prepare-preview
	test -x "$(BOOK386_QEMU_DIR)/install/bin/qemu-system-i386" && \
		test ! tools/book386/qemu-gd5428.patch -nt "$(BOOK386_QEMU_DIR)/install/bin/qemu-system-i386" && \
		test ! tools/book386/qemu-rtl8019.patch -nt "$(BOOK386_QEMU_DIR)/install/bin/qemu-system-i386" && \
		test ! tools/book386/qemu-rtl8019.c -nt "$(BOOK386_QEMU_DIR)/install/bin/qemu-system-i386" && \
		test ! tools/book386/qemu-sdl-keyup.patch -nt "$(BOOK386_QEMU_DIR)/install/bin/qemu-system-i386" && \
		test -r "$(BOOK386_QEMU_DIR)/install/share/qemu/book386-gd5428-isa.rom" || $(MAKE) build-qemu
	$(MAKE) run-qemu IMAGE="$(BOOK386_VM_DIR_DEFAULT)/FiwixOS-Book386.raw" QEMU_CPU=386sx \
		QEMU_VIDEO="$(VIDEO)" QEMU_SNAPSHOT="$(or $(QEMU_SNAPSHOT),0)" \
		QEMU_NET="$(or $(QEMU_NET),rtl8019as)" QEMU_OPL3=1 QEMU_COVOX=1

install-86box:
	sudo apt-get install git build-essential cmake ninja-build pkg-config python3 \
		libfreetype-dev libpng-dev zlib1g-dev libzstd-dev libarchive-dev libsdl3-dev \
		libopenal-dev librtmidi-dev libfluidsynth-dev libsndfile1-dev libslirp-dev \
		libx11-dev libxi-dev libevdev-dev libxkbcommon-dev libxkbcommon-x11-dev libserialport-dev \
		libvdeplug-dev qt6-base-dev qt6-base-private-dev qt6-tools-dev \
		qt6-tools-dev-tools qt6-l10n-tools
	$(MAKE) build-86box

build-86box:
	env -u CC -u LD -u CFLAGS -u LDFLAGS -u LANG \
		bash tools/book386/build-86box.sh "$(BOOK386_86BOX_DIR)"

run-86box: export BOOK386_VM_DIR := $(BOOK386_VM_DIR_DEFAULT)
run-86box: export BOOK386_VM_PROFILE := $(PROFILE)
run-86box: export BOOK386_86BOX_VIDEO := $(VIDEO)
run-86box:
	python3 tools/book386/run-86box.py "$$BOOK386_VM_DIR" \
		"$(abspath $(BOOK386_86BOX_DIR))/install/bin/86Box" "$$BOOK386_VM_PROFILE" \
		--video "$$BOOK386_86BOX_VIDEO"

install-qemu:
	sudo apt-get install qemu-system-x86 qemu-system-gui

build-qemu:
	env -u CC -u LD -u CFLAGS -u LDFLAGS -u LANG \
		python3 -B tools/book386/build-qemu.py "$(BOOK386_QEMU_DIR)"

run-qemu: export BOOK386_QEMU_IMAGE := $(IMAGE)
run-qemu: export BOOK386_QEMU_NET := $(QEMU_NET)
run-qemu: export BOOK386_QEMU_OPL3 := $(QEMU_OPL3)
run-qemu: export BOOK386_QEMU_COVOX := $(QEMU_COVOX)
run-qemu: export BOOK386_QEMU_CPU := $(QEMU_CPU)
run-qemu: export BOOK386_QEMU_VIDEO := $(QEMU_VIDEO)
run-qemu: export BOOK386_QEMU_SNAPSHOT := $(QEMU_SNAPSHOT)
run-qemu: export BOOK386_QEMU_LOCAL := $(abspath $(BOOK386_QEMU_DIR))/install/bin/qemu-system-i386
run-qemu: export BOOK386_QEMU_386_BIOS := $(abspath $(BOOK386_QEMU_DIR))/install/share/qemu/book386-bios-386sx.bin
run-qemu:
	bash tools/book386/run-qemu.sh "$$BOOK386_QEMU_IMAGE"

check-isa:
	python3 tools/book386/check-isa.py fiwix

check: check-isa
	$(MAKE) host-tests

host-tests:
	bash tools/book386/run-host-tests.sh

clean:
	$(MAKE) -C $(BOOK386_GFX_DIR) clean
	@for n in $(DIRS) ; do (cd $$n ; $(MAKE) clean) || exit ; done
	$(MAKE) -C $(SOFTFLOAT_DIR) clean
	rm -f *.o fiwix System.map.gz include/fiwix/version.h
	rm -rf build/book386-tests build/packages
