/* LIM EMS page mapping for the Book386 real-mode monitor. */
#include <fiwix/types.h>
#include <fiwix/fcntl.h>
#include <fiwix/mman.h>
#include <fiwix/unistd.h>
#include <fiwix/vm86.h>
#include "dos-ems.h"

#define PAGE_BYTES 16384U
#define EXPANDED_PAGES 256
#define PHYSICAL_PAGES 28
#define MAX_HANDLES 8
#define NO_PAGE 0xffffU

static struct {
	unsigned short pages[EXPANDED_PAGES];
	unsigned int count;
} handles[MAX_HANDLES];
static unsigned char owner[EXPANDED_PAGES];
static struct {
	unsigned short expanded_page;
	int saved;
} slots[PHYSICAL_PAGES];
static int backing = -1;

static int sys(int number, int a, int b, int c)
{
	int result;
	__asm__ volatile("int $0x80" : "=a"(result)
			 : "0"(number), "b"(a), "c"(b), "d"(c) : "memory", "cc");
	return result;
}

static unsigned int slot_segment(unsigned int slot)
{
	return slot < 4 ? 0xd000 + slot * 0x400 : 0x4000 + (slot - 4) * 0x400;
}

static int open_backing(void)
{
	if(backing >= 0) return 0;

	char path[] = "/tmp/book386-ems-00000000";
	unsigned int pid = sys(SYS_getpid, 0, 0, 0);
	for(unsigned int i = 0; i < 8; i++) {
		path[sizeof(path) - 2 - i] = "0123456789abcdef"[(pid >> (i * 4)) & 15];
	}
	int fd = sys(SYS_open, (int)path, O_CREAT | O_EXCL | O_RDWR, 0600);
	if(fd < 0) return -1;
	int unlinked = sys(SYS_unlink, (int)path, 0, 0);
	if(unlinked || sys(SYS_ftruncate, fd, (EXPANDED_PAGES + PHYSICAL_PAGES) * PAGE_BYTES, 0)) {
		sys(SYS_close, fd, 0, 0);
		return -1;
	}
	for(unsigned int i = 0; i < PHYSICAL_PAGES; i++) slots[i].expanded_page = NO_PAGE;
	backing = fd;
	return 0;
}

static unsigned int free_pages(void)
{
	unsigned int count = 0;
	for(unsigned int i = 0; i < EXPANDED_PAGES; i++)
		count += owner[i] == 0;
	return count;
}

static unsigned int allocate(struct vm86_state *cpu)
{
	unsigned int count = cpu->ebx & 65535;
	if(!count) return 0x89;
	if(count > free_pages()) return 0x88;

	for(unsigned int handle = 1; handle < MAX_HANDLES; handle++) {
		if(handles[handle].count) continue;
		for(unsigned int i = 0, n = 0; n < count; i++) {
			if(owner[i]) continue;
			owner[i] = handle;
			handles[handle].pages[n++] = i;
		}
		handles[handle].count = count;
		cpu->edx = (cpu->edx & 0xffff0000U) | handle;
		return 0;
	}
	return 0x85;
}

static unsigned int map_page(volatile unsigned char *memory, unsigned int slot,
			     unsigned int handle, unsigned int logical)
{
	unsigned int page = NO_PAGE;
	if(slot >= PHYSICAL_PAGES) return 0x8b;
	if(logical != NO_PAGE) {
		if(handle >= MAX_HANDLES || !handles[handle].count) return 0x83;
		if(logical >= handles[handle].count) return 0x8a;
		page = handles[handle].pages[logical];
	}
	if(slots[slot].expanded_page == page) return 0;

	unsigned int address = slot_segment(slot) << 4;
	unsigned int original = (EXPANDED_PAGES + slot) * PAGE_BYTES;
	if(!slots[slot].saved) {
		if(sys(SYS_lseek, backing, original, 0) != (int)original ||
		   sys(SYS_write, backing, (int)(memory + address), PAGE_BYTES) != PAGE_BYTES)
			return 0x80;
		slots[slot].saved = 1;
	}

	struct mmap request = {address, PAGE_BYTES, PROT_READ | PROT_WRITE | PROT_EXEC,
			       MAP_FIXED | MAP_SHARED, backing,
			       page == NO_PAGE ? original : page * PAGE_BYTES};
	if(sys(SYS_old_mmap, (int)&request, 0, 0) != (int)address)
		return 0x80;
	slots[slot].expanded_page = page;
	return 0;
}

static unsigned int release(volatile unsigned char *memory, unsigned int handle)
{
	if(handle >= MAX_HANDLES || !handles[handle].count) return 0x83;
	for(unsigned int i = 0; i < PHYSICAL_PAGES; i++) {
		unsigned int page = slots[i].expanded_page;
		if(page != NO_PAGE && owner[page] == handle) {
			unsigned int result = map_page(memory, i, handle, NO_PAGE);
			if(result) return result;
		}
	}
	for(unsigned int i = 0; i < handles[handle].count; i++)
		owner[handles[handle].pages[i]] = 0;
	handles[handle].count = 0;
	return 0;
}

static unsigned int read_word(const volatile unsigned char *memory, unsigned int address)
{
	return memory[address] | ((unsigned int)memory[address + 1] << 8);
}

static void write_word(volatile unsigned char *memory, unsigned int address, unsigned int value)
{
	memory[address] = value;
	memory[address + 1] = value >> 8;
}

static unsigned int multiple_map(struct vm86_state *cpu, volatile unsigned char *memory,
				 unsigned int mode, unsigned int handle)
{
	unsigned int offset = cpu->esi & 65535;
	unsigned int count = cpu->ecx & 65535;
	unsigned int list = ((unsigned int)cpu->ds << 4) + offset;
	unsigned short pages[PHYSICAL_PAGES], slots_to_map[PHYSICAL_PAGES];
	if(mode > 1 || count > PHYSICAL_PAGES || offset + count * 4 > 65536) return 0x8f;
	if(handle >= MAX_HANDLES || !handles[handle].count) return 0x83;

	for(unsigned int i = 0; i < count; i++) {
		unsigned int page = read_word(memory, list + i * 4);
		unsigned int slot = read_word(memory, list + i * 4 + 2);
		if(mode == 1) {
			unsigned int j = 0;
			while(j < PHYSICAL_PAGES && slot_segment(j) != slot) j++;
			slot = j;
		}
		if(slot >= PHYSICAL_PAGES) return 0x8b;
		if(page != NO_PAGE && page >= handles[handle].count) return 0x8a;
		pages[i] = page;
		slots_to_map[i] = slot;
	}
	for(unsigned int i = 0; i < count; i++) {
		unsigned int result = map_page(memory, slots_to_map[i], handle, pages[i]);
		if(result) return result;
	}
	return 0;
}

void dos_ems_interrupt(struct vm86_state *cpu, volatile unsigned char *memory)
{
	unsigned int command = (cpu->eax >> 8) & 255;
	unsigned int mode = cpu->eax & 255;
	unsigned int handle = cpu->edx & 65535;
	unsigned int result = open_backing() ? 0x80 : 0;

	if(!result) switch(command) {
	case 0x40: break;
	case 0x41:
		cpu->ebx = (cpu->ebx & 0xffff0000U) | slot_segment(0);
		break;
	case 0x42:
		cpu->ebx = (cpu->ebx & 0xffff0000U) | free_pages();
		cpu->edx = (cpu->edx & 0xffff0000U) | EXPANDED_PAGES;
		break;
	case 0x43: result = allocate(cpu); break;
	case 0x44: result = map_page(memory, mode, handle, cpu->ebx & 65535); break;
	case 0x45: result = release(memory, handle); break;
	case 0x46: cpu->eax = (cpu->eax & ~255U) | 0x40; break;
	case 0x50: result = multiple_map(cpu, memory, mode, handle); break;
	case 0x58: {
		unsigned int offset = cpu->edi & 65535;
		if(mode == 0 && offset + PHYSICAL_PAGES * 4 <= 65536) {
			unsigned int list = ((unsigned int)cpu->es << 4) + offset;
			for(unsigned int i = 0; i < PHYSICAL_PAGES; i++) {
				unsigned int slot = (i + 4) % PHYSICAL_PAGES;
				write_word(memory, list + i * 4, slot_segment(slot));
				write_word(memory, list + i * 4 + 2, slot);
			}
		} else if(mode != 1) {
			result = 0x8f;
			break;
		}
		cpu->ecx = (cpu->ecx & 0xffff0000U) | PHYSICAL_PAGES;
		break;
	}
	default: result = 0x84; break;
	}
	cpu->eax = (cpu->eax & ~0xff00U) | (result << 8);
}
