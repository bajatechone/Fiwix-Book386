/* Experimental DOS monitor for Fiwix-Book386. */
#include <fiwix/types.h>
#include <fiwix/errno.h>
#include <fiwix/fcntl.h>
#include <fiwix/ioctl.h>
#include <fiwix/limits.h>
#include <fiwix/mman.h>
#include <fiwix/termios.h>
#include <fiwix/time.h>
#include <fiwix/unistd.h>
#include <fiwix/vm86.h>
#include "dos-audio.h"
#include "dos-display.h"
#include "dos-dpmi.h"
#include "dos-ems.h"
#include "dos-vga.h"
#include "files-graphics.h"

#define DOS_BYTES 0x110000
#define FLOPPY_BYTES (80 * 2 * 18 * 512)
#define HDD_HEADS 16
#define HDD_TRACK 63
#define BOOT_OFFSET 0x7c00
#define BIOS_SEGMENT 0xf000U
#define BIOS_ADDRESS (BIOS_SEGMENT << 4)
#define VIRTUAL_IF 0x0200
#define SCAN_KEY 0x10000
#define CARRY 1
#define ZERO 0x40
#define TEXT_MEMORY 0xb8000
#define VIDEO_MEMORY 0xa0000
#define DISK_SECTOR_BYTES 512U
#define DISK_OVERLAY_SECTORS 512U

static volatile unsigned char *memory;
static struct vm86_state cpu;
static unsigned virtual_if = VIRTUAL_IF;
/* VM86 guests see IOPL 3 so DOS extenders look for a protected-mode host.
 * The kernel still runs them with hardware IOPL 0 and traps their I/O. */
#define REAL_IOPL 0x3000U
static int disk, hard_disk = -1, done, gui, mapped;
static unsigned int hard_bytes;
static struct {
	unsigned int key;
	unsigned char data[DISK_SECTOR_BYTES];
} disk_overlay[DISK_OVERLAY_SECTORS];
static unsigned int overlay_sectors;
static int pending_key = -1;
static struct termios saved_terminal;
static int restore_terminal;
static unsigned char notice[DOS_TEXT_BYTES], last_frame[DOS_RASTER_BYTES];
static unsigned short palette[256];
static unsigned int palette_dirty = 1, dac_index, dac_component, dac_rgb;
static int notice_cursor, last_cursor = -1, last_mode;
static unsigned int vga_status;
static int audio_irq;
static unsigned int pit_period = 54925, pit_elapsed, pit_previous, pit_pending, display_previous;
static unsigned int pit_divisor, pit_high;
static unsigned int pic_mask, key_scan, key_release, key_ticks, key_sequence;
static unsigned char deferred_scans[128];
static unsigned int deferred_head, deferred_count;
static int key_irq;
static struct vm86_state real_parent, suspended_pm;
static struct dos_real_call *real_return;
static struct dos_real_call internal_real_call;
static unsigned int dos_memory_selector;
static int reflecting_interrupt;
static unsigned int suspended_if;
static unsigned int parent_if;

static int sys(int number, int a, int b, int c)
{
	int result;
	__asm__ volatile("int $0x80" : "=a"(result)
			 : "0"(number), "b"(a), "c"(b), "d"(c) : "memory", "cc");
	return result;
}

static void console_byte(unsigned char ch);

static void print(const char *s)
{
	int length = 0;
	while(s[length]) length++;
	if(gui) {
		for(int i = 0; i < length; i++) console_byte(s[i]);
	} else sys(SYS_write, 1, (int)s, length);
}

static void hex(unsigned int value, int digits)
{
	static const char symbols[] = "0123456789abcdef";
	char buffer[8];
	for(int i = digits; i; ) {
		buffer[--i] = symbols[value & 15];
		value >>= 4;
	}
	if(gui) {
		for(int i = 0; i < digits; i++) console_byte(buffer[i]);
	} else sys(SYS_write, 1, (int)buffer, digits);
}

static unsigned int linear(unsigned short segment, unsigned short offset)
{
	return ((unsigned int)segment << 4) + offset;
}

static unsigned int guest_address(unsigned short segment, unsigned int offset, unsigned int width)
{
	return dos_pm_active ? dos_dpmi_address(segment, offset, width) : linear(segment, offset);
}

static unsigned int get(unsigned int address, unsigned int width)
{
	unsigned int value = 0;
	for(unsigned int i = 0; i < width; i++)
		value |= (unsigned int)memory[address + i] << (8 * i);
	return value;
}

static void put(unsigned int address, unsigned int value, unsigned int width)
{
	for(unsigned int i = 0; i < width; i++)
		memory[address + i] = value >> (8 * i);
}

static void console_byte(unsigned char ch)
{
	volatile unsigned char *text = mapped ? memory + TEXT_MEMORY : notice;
	unsigned int pos = mapped ? get(0x450, 2) : (unsigned int)notice_cursor;
	unsigned int x = pos & 255, y = pos >> 8;
	if(x >= DOS_TEXT_COLS || y >= DOS_TEXT_ROWS) x = y = 0;
	switch(ch) {
	case '\r': x = 0; break;
	case '\n': y++; break;
	case '\b': if(x) x--; break;
	case 7: break;
	default:
		text[(y * DOS_TEXT_COLS + x) * 2] = ch;
		text[(y * DOS_TEXT_COLS + x) * 2 + 1] = 7;
		if(++x == DOS_TEXT_COLS) {
			x = 0;
			y++;
		}
		break;
	}
	if(y == DOS_TEXT_ROWS) {
		for(int i = 0; i < DOS_TEXT_BYTES - DOS_TEXT_COLS * 2; i++)
			text[i] = text[i + DOS_TEXT_COLS * 2];
		for(int i = DOS_TEXT_BYTES - DOS_TEXT_COLS * 2; i < DOS_TEXT_BYTES; i += 2) {
			text[i] = ' ';
			text[i + 1] = 7;
		}
		y--;
	}
	if(mapped) put(0x450, (y << 8) | x, 2);
	else notice_cursor = (y << 8) | x;
}

struct display_batch {
	struct dos_packet packets[PIPE_BUF / sizeof(struct dos_packet)];
	unsigned int count;
};

static int keyboard_hooked(void)
{
	return (dos_pm_active || real_return) ? dos_dpmi_vector(9).selector != 0 :
		get(9 * 4, 4) != (BIOS_SEGMENT << 16 | 9 * 4);
}

static int write_packet(struct display_batch *batch, const struct dos_packet *packet)
{
	batch->packets[batch->count++] = *packet;
	if(batch->count < sizeof(batch->packets) / sizeof(*packet) && packet->type != DOS_END)
		return 0;
	unsigned int bytes = batch->count * sizeof(*packet);
	int sent;
	do {
		sent = sys(SYS_write, 1, (int)batch->packets, bytes);
	} while(sent == -EINTR);
	batch->count = 0;
	if(sent != (int)bytes) done = 1;
	return done ? -1 : 0;
}

static void send_display(void)
{
	int raster = mapped && get(0x449, 1) == 0x13;
	int mode = raster ? DOS_RASTER : DOS_TEXT;
	int position = mapped ? (int)get(0x450, 2) : notice_cursor;
	int cursor = raster ? (keyboard_hooked() ? DOS_RASTER_SCAN_KEYS : 0) :
		(position >> 8) * DOS_TEXT_COLS + (position & 255);
	const volatile unsigned char *source = raster ? dos_vga_frame(memory + VIDEO_MEMORY) :
		mapped ? memory + TEXT_MEMORY : notice;
	unsigned int count = raster ? DOS_RASTER_BYTES : DOS_TEXT_BYTES;
	unsigned int changed = mode != last_mode || cursor != last_cursor ||
		(raster && palette_dirty);

	for(unsigned int i = 0; i < count; i++) {
		unsigned char value = source[i];
		changed |= last_frame[i] != value;
		last_frame[i] = value;
	}
	if(!changed) return;

	struct display_batch batch;
	batch.count = 0;
	struct dos_packet packet = { .type = mode, .offset = cursor };
	if(write_packet(&batch, &packet)) return;
	packet.type = DOS_DATA;
	for(unsigned int offset = 0; offset < count; offset += sizeof(packet.data)) {
		packet.offset = offset;
		for(unsigned int i = 0; i < sizeof(packet.data); i++)
			packet.data[i] = offset + i < count ? last_frame[offset + i] : 0;
		if(write_packet(&batch, &packet)) return;
	}
	if(raster) {
		const unsigned char *colors = (const unsigned char *)palette;
		packet.type = DOS_PALETTE;
		for(unsigned int offset = 0; offset < sizeof(palette); offset += sizeof(packet.data)) {
			packet.offset = offset;
			for(unsigned int i = 0; i < sizeof(packet.data); i++)
				packet.data[i] = offset + i < sizeof(palette) ? colors[offset + i] : 0;
			if(write_packet(&batch, &packet)) return;
		}
		palette_dirty = 0;
	}
	packet.type = DOS_END;
	if(write_packet(&batch, &packet)) return;
	last_mode = mode;
	last_cursor = cursor;
}

static void advance(unsigned int length)
{
	cpu.eip += length;
	if(!dos_pm_active || !dos_dpmi_wide(cpu.cs)) cpu.eip &= 0xffff;
}

static void push(unsigned int value, unsigned int width)
{
	unsigned int mask = dos_pm_active && dos_dpmi_wide(cpu.ss) ? ~0U : 0xffffU;
	cpu.esp = (cpu.esp & ~mask) | ((cpu.esp - width) & mask);
	unsigned int address = guest_address(cpu.ss, cpu.esp & mask, width);
	if(address != ~0U) put(address, value, width);
	else done = 1;
}

static unsigned int pop(unsigned int width)
{
	unsigned int mask = dos_pm_active && dos_dpmi_wide(cpu.ss) ? ~0U : 0xffffU;
	unsigned int address = guest_address(cpu.ss, cpu.esp & mask, width);
	unsigned int value = 0;
	if(address != ~0U) value = get(address, width);
	else done = 1;
	cpu.esp = (cpu.esp & ~mask) | ((cpu.esp + width) & mask);
	return value;
}

static void load_flags(unsigned int flags)
{
	virtual_if = flags & VIRTUAL_IF;
	cpu.eflags = flags & ~REAL_IOPL;
}

static unsigned int guest_flags(void)
{
	return cpu.eflags | virtual_if | (dos_pm_active ? 0 : REAL_IOPL);
}

static void status(int error)
{
	cpu.eflags = (cpu.eflags & ~CARRY) | !!error;
	cpu.eax = (cpu.eax & ~0xff00U) | ((unsigned int)error << 8);
}

static unsigned int overlay_slot(unsigned int key)
{
	unsigned int index = key & (DISK_OVERLAY_SECTORS - 1);
	for(unsigned int probes = 0; probes < DISK_OVERLAY_SECTORS; probes++) {
		if(!disk_overlay[index].key || disk_overlay[index].key == key) return index;
		index = (index + 1) & (DISK_OVERLAY_SECTORS - 1);
	}
	return DISK_OVERLAY_SECTORS;
}

static int read_image(int fd, unsigned int offset, unsigned int address, unsigned int bytes)
{
	if(sys(SYS_lseek, fd, offset, 0) != (int)offset) return -EINVAL;
	unsigned int received = 0;
	while(received < bytes) {
		int length = sys(SYS_read, fd, (int)(memory + address + received),
				 bytes - received);
		if(length == -EINTR) continue;
		if(length <= 0) return length ? length : -EINVAL;
		received += length;
	}
	return 0;
}

static int disk_transfer(unsigned int drive, unsigned int offset,
			 unsigned int address, unsigned int bytes, int write)
{
	int fd = drive == 0 ? disk : hard_disk;
	unsigned int capacity = drive == 0 ? FLOPPY_BYTES : hard_bytes;
	if(fd < 0 || offset > capacity || bytes > capacity - offset ||
	   address >= DOS_BYTES || bytes > DOS_BYTES - address) return 4;

	unsigned int sectors = bytes / DISK_SECTOR_BYTES;
	unsigned int key = offset / DISK_SECTOR_BYTES + 1;
	if(drive) key |= 0x80000000U;
	if(write) {
		/* Check every sector before modifying the bounded session overlay. */
		unsigned int needed = 0;
		for(unsigned int i = 0; i < sectors; i++) {
			unsigned int slot = overlay_slot(key + i);
			if(slot == DISK_OVERLAY_SECTORS) return 3;
			if(!disk_overlay[slot].key) needed++;
		}
		if(needed > DISK_OVERLAY_SECTORS - overlay_sectors) return 3;
		overlay_sectors += needed;
	} else {
		int error = read_image(fd, offset, address, bytes);
		/* DOS Retry would repeat the entire read. Do this once for a
		 * transient host I/O error, including a failed partial read. */
		if(error == -EIO) error = read_image(fd, offset, address, bytes);
		if(error) return error == -EIO ? 0x20 : 4;
		if(!overlay_sectors) return 0;
	}
	for(unsigned int i = 0; i < sectors; i++, address += DISK_SECTOR_BYTES) {
		unsigned int slot = overlay_slot(key + i);
		if(write) {
			disk_overlay[slot].key = key + i;
			for(unsigned int j = 0; j < DISK_SECTOR_BYTES; j++)
				disk_overlay[slot].data[j] = memory[address + j];
		} else if(slot < DISK_OVERLAY_SECTORS && disk_overlay[slot].key) {
			for(unsigned int j = 0; j < DISK_SECTOR_BYTES; j++)
				memory[address + j] = disk_overlay[slot].data[j];
		}
	}
	return 0;
}

static void disk_interrupt(unsigned int operation)
{
	unsigned int drive = cpu.edx & 255;
	unsigned int sector = cpu.ecx & 63;
	unsigned int cylinder = ((cpu.ecx & 0xc0) << 2) | ((cpu.ecx >> 8) & 255);
	unsigned int head = (cpu.edx >> 8) & 255;
	unsigned int count = cpu.eax & 255;
	unsigned int heads = drive == 0 ? 2 : HDD_HEADS;
	unsigned int track = drive == 0 ? 18 : HDD_TRACK;
	unsigned int cylinders = drive == 0 ? 80 : hard_bytes / 512 / heads / track;

	if((drive != 0 && drive != 0x80) || (drive == 0x80 && hard_disk < 0)) {
		status(1);
		return;
	}
	if(cylinders > 1024) cylinders = 1024;

	switch(operation) {
	case 0: status(0); return;
	case 2: case 3:
		if(cylinder >= cylinders || head >= heads ||
		   !sector || sector > track || !count ||
		   ((cpu.ebx & 0xffff) + count * 512 > 65536)) {
			status(4);
		} else {
			status(disk_transfer(drive, ((cylinder * heads + head) * track + sector - 1) * 512,
					     linear(cpu.es, cpu.ebx), count * 512, operation == 3));
		}
		return;
	case 8:
		cylinder = cylinders - 1;
		cpu.ebx = (cpu.ebx & ~255U) | (drive == 0 ? 4 : 0);
		cpu.ecx = (cpu.ecx & 0xffff0000U) | ((cylinder & 255) << 8) |
			((cylinder >> 2) & 0xc0) | track;
		cpu.edx = (cpu.edx & 0xffff0000U) | ((heads - 1) << 8) | 1;
		cpu.es = BIOS_SEGMENT;
		cpu.edi = (cpu.edi & 0xffff0000U) | 0x500;
		status(0);
		return;
	case 0x15:
		status(drive == 0 ? 1 : 3);
		cpu.eflags &= ~CARRY;
		if(drive == 0x80) {
			unsigned int blocks = hard_bytes / 512;
			cpu.ecx = (cpu.ecx & 0xffff0000U) | (blocks >> 16);
			cpu.edx = (cpu.edx & 0xffff0000U) | (blocks & 65535);
		}
		return;
	case 0x16:
		if(drive == 0) {
			status(0);
			return;
		}
		break;
	case 0x41:
		if(drive == 0x80 && (cpu.ebx & 65535) == 0x55aa) {
			cpu.ebx = (cpu.ebx & 0xffff0000U) | 0xaa55;
			cpu.ecx = (cpu.ecx & 0xffff0000U) | 1;
			status(0x20);
			cpu.eflags &= ~CARRY;
			return;
		}
		break;
	case 0x42: case 0x43: {
		unsigned int packet = linear(cpu.ds, cpu.esi);
		if(packet > DOS_BYTES - 16) break;
		unsigned int lba = get(packet + 8, 4);
		unsigned int buffer_offset = get(packet + 4, 2);
		count = get(packet + 2, 2);
		if(drive != 0x80 || get(packet, 2) != 16 || get(packet + 12, 4) ||
		   lba >= hard_bytes / 512 || !count || count > 127 ||
		   count * 512 + buffer_offset > 65536) {
			status(4);
		} else {
			status(disk_transfer(drive, lba * 512, linear(get(packet + 6, 2), buffer_offset),
					     count * 512, operation == 0x43));
		}
		return;
	}
	case 0x48: {
		unsigned int params = linear(cpu.ds, cpu.esi);
		if(drive != 0x80 || params > DOS_BYTES - 26 || get(params, 2) < 26) break;
		put(params, 26, 2);
		put(params + 2, 2, 2); /* Geometry valid. */
		put(params + 4, cylinders, 4);
		put(params + 8, heads, 4);
		put(params + 12, track, 4);
		put(params + 16, hard_bytes / 512, 4);
		put(params + 20, 0, 4);
		put(params + 24, 512, 2);
		status(0);
		return;
	}
	}
	status(1);
}

static void video_interrupt(unsigned int operation)
{
	switch(operation) {
	case 0:
		put(0x449, cpu.eax & 0x7f, 1);
		dos_vga_reset(cpu.eax & 0x7f);
		put(0x450, 0, 2);
		if(gui && !(cpu.eax & 0x80)) {
			if((cpu.eax & 0x7f) == 0x13) {
				for(int i = 0; i < DOS_RASTER_BYTES; i++) memory[VIDEO_MEMORY + i] = 0;
			} else {
				for(int i = 0; i < DOS_TEXT_BYTES; i += 2)
					put(TEXT_MEMORY + i, 0x0720, 2);
			}
		} else if(!gui) print("\033[2J\033[H");
		break;
	case 2:
		put(0x450, cpu.edx, 2);
		break;
	case 3:
		cpu.ecx = (cpu.ecx & 0xffff0000U) | 0x0607;
		cpu.edx = (cpu.edx & 0xffff0000U) | get(0x450, 2);
		break;
	case 0x0e: {
		char ch = cpu.eax;
		if(gui) console_byte(ch);
		else sys(SYS_write, 1, (int)&ch, 1);
		break;
	}
	case 0x0f:
		cpu.eax = (cpu.eax & 0xffff0000U) | 0x5000 | get(0x449, 1);
		cpu.ebx &= ~0xff00U;
		break;
	case 0x1a:
		cpu.eax = (cpu.eax & ~255U) | 0x1a;
		cpu.ebx = (cpu.ebx & 0xffff0000U) | 8; /* VGA color. */
		break;
	}
}

static int input_ready(void)
{
	fd_set ready = { {0} };
	struct timeval timeout = {0, 0};
	struct {
		int max_fd;
		fd_set *read, *write, *except;
		struct timeval *timeout;
	} select_args = {1, &ready, 0, 0, &timeout};
	__FD_SET(0, &ready);
	return sys(SYS_oldselect, (int)&select_args, 0, 0) > 0;
}

static const unsigned char bios_scans[] = {
		[8] = 0x0e, [9] = 0x0f, [13] = 0x1c, [27] = 1, [' '] = 0x39,
		['1'] = 2, ['2'] = 3, ['3'] = 4, ['4'] = 5, ['5'] = 6,
		['6'] = 7, ['7'] = 8, ['8'] = 9, ['9'] = 10, ['0'] = 11,
		['q'] = 0x10, ['w'] = 0x11, ['e'] = 0x12, ['r'] = 0x13, ['t'] = 0x14,
		['y'] = 0x15, ['u'] = 0x16, ['i'] = 0x17, ['o'] = 0x18, ['p'] = 0x19,
		['a'] = 0x1e, ['s'] = 0x1f, ['d'] = 0x20, ['f'] = 0x21, ['g'] = 0x22,
		['h'] = 0x23, ['j'] = 0x24, ['k'] = 0x25, ['l'] = 0x26,
		['z'] = 0x2c, ['x'] = 0x2d, ['c'] = 0x2e, ['v'] = 0x2f, ['b'] = 0x30,
		['n'] = 0x31, ['m'] = 0x32, [','] = 0x33, ['.'] = 0x34,
};

/* Console key input carries characters and arrow escape sequences. For
 * programs that hook IRQ1, synthesize a short XT-compatible key press. */
static int bios_key(unsigned char ch)
{
	unsigned char lower = ch >= 'A' && ch <= 'Z' ? ch + ('a' - 'A') : ch;
	unsigned int scan = lower < sizeof(bios_scans) ? bios_scans[lower] : 0;
	return (scan << 8) | ch;
}

static int get_key(int wait, int scan_keys)
{
	unsigned char ch;
	if(deferred_count) {
		if(scan_keys) {
			int key = SCAN_KEY | deferred_scans[deferred_head];
			deferred_head = (deferred_head + 1) % sizeof(deferred_scans);
			deferred_count--;
			return key;
		}
		if(!wait && keyboard_hooked()) return -1;
		if(!keyboard_hooked()) deferred_count = 0;
	}
	if(gui && wait) send_display();
	for(;;) {
		if(done || (!wait && !input_ready())) return -1;
		if(gui) {
			struct files_event event;
			int count = sys(SYS_read, 0, (int)&event, sizeof(event));
			if(count == -EINTR) continue;
			if(count != sizeof(event)) break;
			if(event.type == DOS_KEY_SCAN && event.value && event.value < 256) {
				key_sequence = 0;
				if(scan_keys) return SCAN_KEY | event.value;
				if(!keyboard_hooked()) continue;
				/* A BIOS keyboard check must not swallow a break
				 * byte meant for the game's IRQ1 handler. */
				if(deferred_count < sizeof(deferred_scans)) {
					unsigned int tail = (deferred_head + deferred_count) % sizeof(deferred_scans);
					deferred_scans[tail] = event.value;
					deferred_count++;
				}
				if(!wait) return -1;
				if(!(event.value & 0x80)) {
					unsigned int ch = 1;
					while(ch < sizeof(bios_scans) && bios_scans[ch] != event.value) ch++;
					return (event.value << 8) | (ch < sizeof(bios_scans) ? ch : 0);
				}
				continue;
			}
			if(event.type != FILES_KEY) continue;
			if(event.value == FILES_ESCAPE_KEY) {
				key_sequence = 0;
				return bios_key(27);
			}
			ch = event.value;
			if(ch == 27) {
				key_sequence = 1;
				continue;
			}
			if(key_sequence == 1 && ch == '[') {
				key_sequence = 2;
				continue;
			}
			if(key_sequence == 2 && ch >= 'A' && ch <= 'D') {
				static const unsigned char arrows[] = {0x48, 0x50, 0x4d, 0x4b};
				key_sequence = 0;
				return arrows[ch - 'A'] << 8;
			}
			key_sequence = 0;
		} else {
			int count = sys(SYS_read, 0, (int)&ch, 1);
			if(count == -EINTR) continue;
			if(count != 1) break;
		}
		if(ch == 0x1d) break;
		return bios_key(ch == '\n' ? '\r' : ch == 127 ? 8 : ch);
	}
	done = 1;
	return -1;
}

static void bios_interrupt(unsigned int vector)
{
	unsigned int operation = (cpu.eax >> 8) & 255;

	switch(vector) {
	case 0x08:
		put(0x46c, get(0x46c, 4) + 1, 4);
		break;
	case 0x10:
		video_interrupt(operation);
		break;
	case 0x11:
		cpu.eax = (cpu.eax & 0xffff0000U) | get(0x410, 2);
		break;
	case 0x12:
		cpu.eax = (cpu.eax & 0xffff0000U) | 640;
		break;
	case 0x13:
		disk_interrupt(operation);
		break;
	case 0x15:
		status(0x86);
		break;
	case 0x16:
		switch(operation) {
		case 0: case 0x10:
			if(pending_key < 0) pending_key = get_key(1, 0);
			if(pending_key >= 0) cpu.eax = (cpu.eax & 0xffff0000U) | pending_key;
			pending_key = -1;
			break;
		case 1: case 0x11:
			if(pending_key < 0) pending_key = get_key(0, 0);
			cpu.eflags &= ~ZERO;
			if(pending_key < 0) cpu.eflags |= ZERO;
			else cpu.eax = (cpu.eax & 0xffff0000U) | pending_key;
			break;
		case 2: case 0x12:
			cpu.eax &= 0xffff0000U;
			break;
		}
		break;
	case 0x33:
		if(!(cpu.eax & 0xffff)) cpu.ebx &= 0xffff0000U; /* No DOS mouse driver. */
		break;
	case 0x19:
		done = 1;
		break;
	case 0x1a:
		if(operation == 0) {
			unsigned int ticks = get(0x46c, 4);
			cpu.ecx = (cpu.ecx & 0xffff0000U) | (ticks >> 16);
			cpu.edx = (cpu.edx & 0xffff0000U) | (ticks & 0xffff);
			cpu.eax &= ~255U;
			cpu.eflags &= ~CARRY;
		} else cpu.eflags |= CARRY;
		break;
	case 0x67:
		dos_ems_interrupt(&cpu, memory);
		break;
	}
}

static void interrupt(unsigned int vector);

static void invoke_real_interrupt(unsigned int vector, struct dos_real_call *regs)
{
	real_return = regs;
	suspended_pm = cpu;
	suspended_if = virtual_if;
	dos_pm_active = 0;
	cpu.edi = regs->edi;
	cpu.esi = regs->esi;
	cpu.ebp = regs->ebp;
	cpu.ebx = regs->ebx;
	cpu.edx = regs->edx;
	cpu.ecx = regs->ecx;
	cpu.eax = regs->eax;
	cpu.ds = regs->ds;
	cpu.es = regs->es;
	cpu.fs = regs->fs;
	cpu.gs = regs->gs;
	cpu.ss = regs->ss ? regs->ss : BIOS_SEGMENT;
	cpu.esp = regs->ss ? regs->sp : 0xdc00;
	cpu.cs = BIOS_SEGMENT;
	cpu.eip = DOS_DPMI_RETURN;
	load_flags(regs->flags | VIRTUAL_IF);
	interrupt(vector);
}

static void start_real_interrupt(unsigned int function)
{
	if(function != 0x0300) {
		dos_memory_selector = dos_dpmi_dos_call(&cpu, &internal_real_call);
		if(dos_memory_selector) invoke_real_interrupt(0x21, &internal_real_call);
		return;
	}
	struct dos_real_call *regs = dos_dpmi_real_call(&cpu);
	if(!regs || (cpu.ecx & 0xffff)) {
		cpu.eflags |= CARRY;
		cpu.eax = (cpu.eax & 0xffff0000U) | 0x8021;
		return;
	}
	invoke_real_interrupt(cpu.ebx & 255, regs);
}

static void finish_real_interrupt(void)
{
	struct dos_real_call *regs = real_return;
	regs->edi = cpu.edi;
	regs->esi = cpu.esi;
	regs->ebp = cpu.ebp;
	regs->ebx = cpu.ebx;
	regs->edx = cpu.edx;
	regs->ecx = cpu.ecx;
	regs->eax = cpu.eax;
	regs->ds = cpu.ds;
	regs->es = cpu.es;
	regs->fs = cpu.fs;
	regs->gs = cpu.gs;
	regs->flags = guest_flags();
	cpu = suspended_pm;
	cpu.eflags &= ~CARRY;
	virtual_if = suspended_if;
	real_return = 0;
	dos_pm_active = 1;
	if(dos_memory_selector) {
		dos_dpmi_dos_result(&cpu, regs, dos_memory_selector);
		dos_memory_selector = 0;
	} else if(reflecting_interrupt) {
		cpu.edi = regs->edi;
		cpu.esi = regs->esi;
		cpu.ebp = regs->ebp;
		cpu.ebx = regs->ebx;
		cpu.edx = regs->edx;
		cpu.ecx = regs->ecx;
		cpu.eax = regs->eax;
		cpu.eflags = regs->flags & ~REAL_IOPL;
		reflecting_interrupt = 0;
	}
}

static void reflect_interrupt(unsigned int vector)
{
	unsigned int width = dos_dpmi_client32() ? 4 : 2;
	cpu.eip = pop(width);
	cpu.cs = pop(width);
	load_flags(pop(width));
	internal_real_call = (struct dos_real_call){
		.edi = cpu.edi, .esi = cpu.esi, .ebp = cpu.ebp, .ebx = cpu.ebx,
		.edx = cpu.edx, .ecx = cpu.ecx, .eax = cpu.eax, .flags = guest_flags()
	};
	reflecting_interrupt = 1;
	invoke_real_interrupt(vector, &internal_real_call);
}

static void protected_interrupt(unsigned int vector)
{
	if(vector == 0x31) {
		unsigned int real_function = dos_dpmi_interrupt(&cpu);
		if(real_function) start_real_interrupt(real_function);
		return;
	}
	if(vector == 0x2f && (cpu.eax & 0xffff) == 0x1686) {
		cpu.eax &= 0xffff0000U;
		return;
	}
	if(vector == 0x21 && (cpu.eax & 0xff00) == 0x4c00) {
		unsigned int exit_code = cpu.eax & 0xffff;
		cpu = real_parent;
		cpu.eax = exit_code;
		dos_dpmi_stop();
		virtual_if = parent_if;
		interrupt(0x21);
		return;
	}
	struct dos_pm_vector target = dos_dpmi_vector(vector);
	if(!target.selector) target = dos_dpmi_default_vector(vector);
	unsigned int width = dos_dpmi_client32() ? 4 : 2;
	push(guest_flags(), width);
	push(cpu.cs, width);
	push(cpu.eip, width);
	cpu.cs = target.selector;
	cpu.eip = target.offset;
}

static void hardware_interrupt(unsigned int vector)
{
	if(!dos_pm_active) {
		interrupt(vector);
	} else if(dos_dpmi_vector(vector).selector) {
		interrupt(vector);
		virtual_if = 0;
	} else if(vector == 8) {
		bios_interrupt(vector);
	}
}

static void interrupt(unsigned int vector)
{
	if(dos_pm_active) {
		protected_interrupt(vector);
		return;
	}
	if(vector == 0x2f && (cpu.eax & 0xffff) == 0x1687) {
		cpu.eax = 0;
		cpu.ebx = 1; /* Supports 32-bit clients. */
		cpu.ecx = 3;
		cpu.edx = 0x005a;
		cpu.esi = 0;
		cpu.es = BIOS_SEGMENT;
		cpu.edi = DOS_DPMI_ENTRY;
		return;
	}
	unsigned short ip = get(vector * 4, 2);
	unsigned short cs = get(vector * 4 + 2, 2);

	if(cs == BIOS_SEGMENT && ip == vector * 4) {
		bios_interrupt(vector);
		return;
	}
	if(vector == 0x33 && !cs && !ip) {
		bios_interrupt(vector);
		return;
	}
	push(guest_flags(), 2);
	push(cpu.cs, 2);
	push(cpu.eip, 2);
	cpu.cs = cs;
	cpu.eip = ip;
	cpu.eflags &= ~0x100;
	virtual_if = 0;
}

static unsigned int microseconds(void)
{
	struct timeval now;
	if(sys(SYS_gettimeofday, (int)&now, 0, 0)) return pit_previous;
	return (unsigned int)now.tv_sec * 1000000U + now.tv_usec;
}

static void poll_devices(unsigned int now)
{
	unsigned int elapsed = now - pit_previous;
	pit_previous = now;
	if(elapsed > 100000) elapsed = 100000;
	pit_elapsed += elapsed;
	unsigned int cycles = pit_elapsed / pit_period;
	pit_elapsed -= cycles * pit_period;
	pit_pending += cycles;
	if(pit_pending > 16) pit_pending = 16;

	if(!keyboard_hooked()) {
		key_irq = key_scan = key_ticks = deferred_count = 0;
		return;
	}
	if(key_irq || key_scan) return;
	if(key_ticks && --key_ticks == 0) {
		key_scan = key_release | 0x80;
		key_irq = 1;
	} else if(!key_ticks) {
		int key = get_key(0, 1);
		if(key > 0 && (key & SCAN_KEY)) {
			key_scan = key & 255;
			key_irq = 1;
		} else if(key > 0) {
			key_release = key_scan = (unsigned int)key >> 8;
			key_irq = key_scan != 0;
			key_ticks = key_irq ? 4 : 0;
		}
	}
}

static void service_devices(void)
{
	unsigned int now = microseconds();
	if(now - pit_previous < 10000) return;
	audio_irq |= dos_audio_service(memory, DOS_BYTES, now);
	poll_devices(now);
	if(gui && now - display_previous >= 60000) {
		display_previous = now;
		send_display();
	}
}

static unsigned int io_read(unsigned int port)
{
	switch(port) {
	case 0x21: return pic_mask;
	case 0x60: {
		unsigned int scan = key_scan;
		key_scan = 0;
		return scan;
	}
	case 0x64: return key_scan != 0;
	case 0x92: return 2; /* A20 enabled. */
	case 0x3da: return (vga_status++ & 1) ? 9 : 0;
	default: {
		int value = dos_vga_read(port);
		if(value < 0) value = dos_audio_read(port);
		return value < 0 ? 0xff : (unsigned int)value;
	}
	}
}

static void io_write(unsigned int port, unsigned int value)
{
	if(port == 0x20) {
		return; /* IRQ delivery is serialized by the guest's virtual IF. */
	} else if(port == 0x21) {
		pic_mask = value;
	} else if(port == 0x43 && (value & 0xf0) == 0x30) {
		pit_high = 0;
	} else if(port == 0x40) {
		if(!pit_high) {
			pit_divisor = value;
		} else {
			pit_divisor |= value << 8;
			pit_period = (pit_divisor ? pit_divisor : 65536) * 1000 / 1193;
		}
		pit_high ^= 1;
	} else if(port == 0x3c8) {
		dac_index = value & 255;
		dac_component = dac_rgb = 0;
	} else if(port == 0x3c9) {
		unsigned int color = value & 63;
		if(dac_component == 0) dac_rgb = (color >> 1) << 11;
		else if(dac_component == 1) dac_rgb |= color << 5;
		else {
			palette[dac_index] = dac_rgb | (color >> 1);
			dac_index = (dac_index + 1) & 255;
			palette_dirty = 1;
		}
		dac_component = (dac_component + 1) % 3;
	} else if((port >= 0x3c4 && port <= 0x3c5) ||
		  (port >= 0x3ce && port <= 0x3cf) ||
		  (port >= 0x3d4 && port <= 0x3d5)) {
		dos_vga_write(port, value, memory + VIDEO_MEMORY);
	} else dos_audio_write(port, value);
}

static unsigned int input_port(unsigned int port, unsigned int bytes)
{
	unsigned int value = 0;
	for(unsigned int i = 0; i < bytes; i++)
		value |= io_read((port + i) & 0xffff) << (8 * i);
	return value;
}

static void output_port(unsigned int port, unsigned int value, unsigned int bytes)
{
	for(unsigned int i = 0; i < bytes; i++)
		io_write((port + i) & 0xffff, (value >> (8 * i)) & 255);
}

static int string_io(unsigned int op, unsigned int width, unsigned int length,
		     int repeat, int wide_address, unsigned short segment)
{
	unsigned int count = repeat ? (wide_address ? cpu.ecx : cpu.ecx & 0xffff) : 1;
	unsigned int *index = op & 2 ? &cpu.esi : &cpu.edi;
	unsigned int mask = wide_address ? ~0U : 0xffff;
	unsigned int port = cpu.edx & 0xffff;
	unsigned int bytes = op & 1 ? width : 1;
	unsigned int step = cpu.eflags & 0x400 ? -bytes : bytes;
	unsigned int limit = count > 1024 ? 1024 : count;

	for(unsigned int i = 0; i < limit; i++) {
		unsigned int offset = *index & mask;
		unsigned int address = guest_address(op & 2 ? segment : cpu.es, offset, bytes);
		if(address == ~0U || (!dos_pm_active && offset > 0x10000 - bytes)) return -1;
		if(op & 2) output_port(port, get(address, bytes), bytes);
		else put(address, input_port(port, bytes), bytes);
		*index = (*index & ~mask) | ((*index + step) & mask);
	}
	if(repeat) cpu.ecx = (cpu.ecx & ~mask) | (count - limit);
	if(count == limit) advance(length);
	return 0;
}

static int emulate(void)
{
	int default_wide = dos_pm_active && dos_dpmi_wide(cpu.cs);
	unsigned int op = 0, width = default_wide ? 4 : 2, length = 0;
	int repeat = 0, wide_address = default_wide;
	unsigned short segment = cpu.ds;
	for(;;) {
		if(length == 15) return -1;
		unsigned int address = guest_address(cpu.cs, cpu.eip + length++, 1);
		if(address == ~0U) return -1;
		op = get(address, 1);
		switch(op) {
		case 0x66: width = default_wide ? 2 : 4; continue;
		case 0x67: wide_address = !default_wide; continue;
		case 0xf2: case 0xf3: repeat = 1; continue;
		case 0x26: segment = cpu.es; continue;
		case 0x2e: segment = cpu.cs; continue;
		case 0x36: segment = cpu.ss; continue;
		case 0x3e: segment = cpu.ds; continue;
		case 0x64: segment = cpu.fs; continue;
		case 0x65: segment = cpu.gs; continue;
		}
		break;
	}
	switch(op) {
	case 0xfa: virtual_if = 0; break;
	case 0xfb: virtual_if = VIRTUAL_IF; break;
	case 0x9c: push(guest_flags(), width); break;
	case 0x9d: load_flags(pop(width)); break;
	case 0xcf:
		cpu.eip = pop(width);
		cpu.cs = pop(width);
		load_flags(pop(width));
		return 0;
	case 0xcd: {
		unsigned int address = guest_address(cpu.cs, cpu.eip + length, 1);
		if(address == ~0U) return -1;
		unsigned int vector = get(address, 1);
		advance(length + 1);
		interrupt(vector);
		return 0;
	}
	case 0xf4:
		if(!dos_pm_active && cpu.cs == BIOS_SEGMENT && cpu.eip == DOS_DPMI_ENTRY) {
			unsigned short ip = pop(2), cs = pop(2);
			real_parent = cpu;
			real_parent.cs = cs;
			real_parent.eip = ip;
			parent_if = virtual_if;
			cpu.eax = 0x5100; /* Ask DOS for the current PSP. */
			cpu.eip = DOS_DPMI_PSP_RETURN;
			interrupt(0x21);
			return 0;
		}
		if(!dos_pm_active && cpu.cs == BIOS_SEGMENT && cpu.eip == DOS_DPMI_PSP_RETURN) {
			unsigned short psp = cpu.ebx;
			cpu = real_parent;
			virtual_if = parent_if;
			if(dos_dpmi_start(&cpu, psp, BIOS_SEGMENT)) {
				cpu.eax = (cpu.eax & 0xffff0000U) | 0x8011;
				cpu.eflags |= CARRY;
			}
			return 0;
		}
		if(real_return && !dos_pm_active && cpu.cs == BIOS_SEGMENT && cpu.eip == DOS_DPMI_RETURN) {
			finish_real_interrupt();
			return 0;
		}
		if(dos_pm_active && cpu.eip >= DOS_DPMI_STUB_BASE && cpu.eip < DOS_DPMI_STUB_BASE + 256) {
			unsigned int vector = cpu.eip - DOS_DPMI_STUB_BASE;
			if(cpu.cs == dos_dpmi_default_vector(vector).selector) {
				reflect_interrupt(vector);
				return 0;
			}
		}
		if(cpu.cs == BIOS_SEGMENT && cpu.eip < 1024 && !(cpu.eip & 3)) {
			bios_interrupt(cpu.eip / 4);
			cpu.eip = pop(2);
			cpu.cs = pop(2);
			load_flags((pop(2) & ~(CARRY | ZERO)) | (cpu.eflags & (CARRY | ZERO)));
			return 0;
		}
		break;
	case 0xe4: case 0xe5: case 0xe6: case 0xe7:
	case 0xec: case 0xed: case 0xee: case 0xef: {
		unsigned int port = cpu.edx & 0xffff;
		if(op < 0xec) {
			unsigned int address = guest_address(cpu.cs, cpu.eip + length++, 1);
			if(address == ~0U) return -1;
			port = get(address, 1);
		}
		unsigned int bytes = op & 1 ? width : 1;
		if(!(op & 2)) {
			unsigned int mask = bytes == 1 ? 255 : bytes == 2 ? 65535 : ~0U;
			cpu.eax = (cpu.eax & ~mask) | input_port(port, bytes);
		} else output_port(port, cpu.eax, bytes);
		break;
	}
	case 0x6c: case 0x6d: case 0x6e: case 0x6f:
		return string_io(op, width, length, repeat, wide_address, segment);
	default:
		print("\r\nUnhandled DOS instruction ");
		hex(op, 2);
		return -1;
	}
	advance(length);
	return 0;
}

/* Report an absent coprocessor to real-mode detection code. On a 386
 * without a 387, FNSTCW leaves the probe's sentinel in memory. */
static int no_coprocessor(void)
{
	if(dos_pm_active) return -1;
	unsigned int address = linear(cpu.cs, cpu.eip);
	if(cpu.eip > 0xfffc) return -1;
	unsigned int opcode = get(address, 1);
	unsigned int operand = get(address + 1, 1);
	if(opcode == 0xdb && operand == 0xe3) { /* FNINIT */
		advance(2);
		return 0;
	}
	if(opcode != 0xd9 || (operand & 0x38) != 0x38 || operand >= 0xc0)
		return -1;
	/* FNSTCW m16, including the 16-bit direct-address form. */
	unsigned int mode = operand >> 6;
	unsigned int displacement = mode == 1 ? 1 : mode == 2 || operand == 0x3e ? 2 : 0;
	advance(2 + displacement);
	return 0;
}

/* POPF and IRET at ring 3 leave hardware IF unchanged. While the
 * protected client has virtual IF clear, step up to its next flags
 * instruction and emulate it before letting the client continue. */
static int protected_flags_instruction(void)
{
	unsigned int offset = cpu.eip;
	unsigned int width = dos_dpmi_wide(cpu.cs) ? 4 : 2;
	unsigned int op, override = 0;
	for(;;) {
		if(offset - cpu.eip >= 15) return 0;
		unsigned int address = guest_address(cpu.cs, offset, 1);
		if(address == ~0U) return 0;
		op = get(address, 1);
		switch(op) {
		case 0x66: override = 1; break;
		case 0x26: case 0x2e: case 0x36: case 0x3e: case 0x64: case 0x65:
		case 0x67: case 0xf2: case 0xf3: break;
		default: goto instruction;
		}
		offset++;
	}
instruction:
	if(override) width = 6 - width;
	switch(op) {
	case 0x9c: push(guest_flags(), width); break;
	case 0x9d: load_flags(pop(width)); break;
	case 0xcf:
		cpu.eip = pop(width);
		cpu.cs = pop(width);
		load_flags(pop(width));
		return 1;
	default: return 0;
	}
	advance(offset - cpu.eip + 1);
	return 1;
}

static void bios_init(void)
{
	static const unsigned char floppy_params[] = {
		0xdf, 2, 0x25, 2, 18, 0x1b, 0xff, 0x6c, 0xf6, 0x0f, 8
	};
	for(unsigned int i = 0; i < 256; i++) {
		put(i * 4, (BIOS_SEGMENT << 16) | (i * 4), 4);
		put(BIOS_ADDRESS + i * 4, 0xf4, 1);
	}
	put(0x33 * 4, 0, 4); /* DOS programs probe the IVT for a mouse driver. */
	put(0x1e * 4, (BIOS_SEGMENT << 16) | 0x500, 4);
	put(0x41 * 4, 0, 4);
	put(0x46 * 4, 0, 4);
	for(unsigned int i = 0; i < sizeof(floppy_params); i++)
	put(BIOS_ADDRESS + 0x500 + i, floppy_params[i], 1);
	put(BIOS_ADDRESS + DOS_DPMI_ENTRY, 0xf4, 1);
	put(BIOS_ADDRESS + DOS_DPMI_RETURN, 0xf4, 1);
	put(BIOS_ADDRESS + DOS_DPMI_PSP_RETURN, 0xf4, 1);
	for(unsigned int i = 0; i < 256; i++) put(BIOS_ADDRESS + DOS_DPMI_STUB_BASE + i, 0xf4, 1);
	put(0x410, 0x21, 2); /* One floppy and color text. */
	put(0x413, 640, 2);
	put(0x449, 3, 1);
	put(0x44a, 80, 2);
	put(0x44c, 4000, 2);
	put(0x463, 0x3d4, 2);
	put(0x475, hard_disk >= 0, 1);
	put(0x484, 24, 1);
	put(0x485, 16, 2);
	put(BIOS_ADDRESS + 0x700, 0x36383342, 4); /* B386 for the DOS XMS shim. */
	put(0xffffe, 0xfc, 1); /* AT-compatible BIOS model byte. */
	dos_vga_reset(3);
	for(int i = 0; i < DOS_TEXT_BYTES; i += 2) put(TEXT_MEMORY + i, 0x0720, 2);
	for(unsigned int i = 0; i < 256; i++)
		palette[i] = ((i >> 3) << 11) | ((i >> 2) << 5) | (i >> 3);
}

static int equal(const char *a, const char *b)
{
	while(*a && *a == *b) { a++; b++; }
	return *a == *b;
}

int entry(unsigned int *initial_stack)
{
	const char **argv = (const char **)(initial_stack + 1);
	struct mmap mapping = {0, DOS_BYTES, PROT_READ | PROT_WRITE | PROT_EXEC,
			       MAP_FIXED | MAP_PRIVATE | MAP_ANONYMOUS, -1, 0};
	int result = 1;

	gui = initial_stack[0] >= 3 && equal(argv[1], "--gui");
	unsigned int path_arg = gui ? 2 : 1;
	if(initial_stack[0] <= path_arg || initial_stack[0] > path_arg + 2) {
		print("Usage: book386-dos FLOPPY.img [HARD.img] (writes are discarded on exit)\n");
		goto finish;
	}
	disk = sys(SYS_open, (int)argv[path_arg], O_RDONLY, 0);
	if(disk < 0 || sys(SYS_lseek, disk, 0, 2) != FLOPPY_BYTES) {
		print("Place a 1.44 MB boot floppy image at ~/dos.img.\r\n");
		goto finish;
	}
	const char *hard_path = initial_stack[0] == path_arg + 2 ? argv[path_arg + 1] :
		gui ? "dos-hard.img" : 0;
	if(hard_path) {
		hard_disk = sys(SYS_open, (int)hard_path, O_RDONLY, 0);
		if(hard_disk >= 0) {
			int size = sys(SYS_lseek, hard_disk, 0, 2);
			if(size < HDD_HEADS * HDD_TRACK * 512 || (size & 511)) {
				print("Invalid hard disk image size.\r\n");
				goto finish;
			}
			hard_bytes = size;
		} else if(!gui || hard_disk != -ENOENT) {
			print("Could not open the DOS hard disk image.\r\n");
			goto finish;
		}
	}
	int base = sys(SYS_old_mmap, (int)&mapping, 0, 0);
	if(base != 0) {
		print("Could not map low DOS memory.\n");
		goto finish;
	}
	/* Tell the compiler this is a mapped linear address, not a C null
	 * object whose dereferences it can replace with a trap. */
	__asm__ volatile("" : "+r"(base));
	memory = (volatile unsigned char *)base;
	for(unsigned int address = 1; address < DOS_BYTES; address += 4096)
		memory[address] = 0;
	mapped = 1;
	bios_init();
	if(disk_transfer(0, 0, BOOT_OFFSET, 512, 0) || get(BOOT_OFFSET + 510, 2) != 0xaa55) {
		print("The floppy does not have a boot sector.\n");
		goto finish;
	}
	cpu.eip = cpu.esp = BOOT_OFFSET;
	if(!gui && !sys(SYS_ioctl, 0, TCGETS, (int)&saved_terminal)) {
		struct termios options = saved_terminal;
		options.c_lflag &= ~(ICANON | ECHO | ISIG);
		options.c_iflag &= ~(ICRNL | IXON);
		options.c_cc[VMIN] = 1;
		options.c_cc[VTIME] = 0;
		restore_terminal = !sys(SYS_ioctl, 0, TCSETS, (int)&options);
	}
	print("Book386 DOS monitor. Ctrl+] exits.\r\n");
	unsigned int exits_since_service = 0;
	display_previous = pit_previous = microseconds();
	while(!done) {
		/* During port polling or protected-mode single-stepping, most
		 * host timer IRQs may land in the monitor rather than the guest. */
		if(++exits_since_service == 32) {
			exits_since_service = 0;
			service_devices();
		}
		/* Service pending device edges before replaying overdue timer
		 * ticks. The timer backlog can otherwise starve the DSP IRQ. */
		if(virtual_if && audio_irq && !(pic_mask & 0x20) &&
		   !(real_return && dos_dpmi_vector(0x0d).selector)) {
			audio_irq = 0;
			hardware_interrupt(0x0d); /* IRQ 5 on the real-mode master PIC. */
		} else if(virtual_if && key_irq && !(pic_mask & 2) &&
			  !(real_return && dos_dpmi_vector(9).selector)) {
			key_irq = 0;
			hardware_interrupt(9);
		} else if(virtual_if && pit_pending && !(pic_mask & 1)) {
			pit_pending--;
			hardware_interrupt(8);
		}
		int result;
		if(dos_pm_active) {
			if(!virtual_if && protected_flags_instruction()) continue;
			dos_pm.state = cpu;
			if(!virtual_if) dos_pm.state.eflags |= VM86_EFLAGS_TF | VM86_PM_BATCH_TF;
			result = sys(SYS_vm86, VM86_RUN_PM, (int)&dos_pm, 0);
			cpu = dos_pm.state;
			cpu.eflags &= ~VM86_EFLAGS_TF;
		} else {
			result = sys(SYS_vm86, VM86_RUN, (int)&cpu, 0);
		}
		if(result) {
			print("VM86 monitor syscall failed.\r\n");
			goto finish;
		}
		if(cpu.reason == VM86_HOST_IRQ) {
			exits_since_service = 0;
			service_devices();
			continue;
		}
		/* The EMS window is demand-mapped by the host VM system. Fault
		 * the page in from protected mode and retry the DOS instruction. */
		if(cpu.reason == 14 && !(cpu.error & 1) &&
		   dos_dpmi_fault(cpu.fault_address)) {
			volatile unsigned char *page = memory + cpu.fault_address;
			unsigned char value = *page;
			if(cpu.error & 2) *page = value;
			continue;
		}
		if(cpu.reason == 13 && (!cpu.error || (dos_pm_active && (cpu.error & 2))) &&
		   !emulate()) continue;
		if(cpu.reason == 7 && !no_coprocessor()) continue;
		if(cpu.reason == 1 && dos_pm_active && !virtual_if) continue;
		print("\r\nDOS trap ");
		hex(cpu.reason, 4);
		print(" at ");
		hex(cpu.cs, 4);
		print(":");
		hex(cpu.eip, dos_pm_active ? 8 : 4);
		print(" error ");
		hex(cpu.error, 4);
		print(" address ");
		hex(cpu.fault_address, 8);
		print("\r\n");
		goto finish;
	}
	result = 0;
finish:
	if(gui && !done) {
		if(mapped) put(0x449, 3, 1);
		send_display();
		while(!done) get_key(1, 0);
	}
	if(restore_terminal) sys(SYS_ioctl, 0, TCSETS, (int)&saved_terminal);
	sys(SYS_exit, result, 0, 0);
	return result;
}
