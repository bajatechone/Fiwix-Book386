/* Experimental DPMI descriptor, memory and interrupt services. */
#include <fiwix/types.h>
#include <fiwix/linker.h>
#include <fiwix/mman.h>
#include <fiwix/unistd.h>
#include "dos-dpmi.h"

#define ALLOCATIONS 32
#define EXTENDED_BYTES (8U * 1024 * 1024)
#define BAD_ADDRESS (~0U)
#define CONVENTIONAL_END 0x110000U

struct vm86_pm_state dos_pm;
int dos_pm_active;

static struct dos_pm_vector vectors[256], exceptions[32];
static unsigned short dos_blocks[VM86_PM_DESCRIPTORS];
static unsigned short default_code;
static int client32;
static volatile unsigned short *psp_environment;
static unsigned short environment_segment;
static struct {
	unsigned int address, bytes;
} allocations[ALLOCATIONS];

static int sys(int number, int a, int b, int c)
{
	int result;
	__asm__ volatile("int $0x80" : "=a"(result)
			 : "0"(number), "b"(a), "c"(b), "d"(c) : "memory", "cc");
	return result;
}

static struct vm86_pm_descriptor *descriptor(unsigned short selector)
{
	if((selector & 7) != 7 || (selector >> 3) >= VM86_PM_DESCRIPTORS) return 0;
	struct vm86_pm_descriptor *desc = &dos_pm.descriptors[selector >> 3];
	return desc->flags & VM86_PM_PRESENT ? desc : 0;
}

static int guest_range(unsigned int address, unsigned int width)
{
	if(address < CONVENTIONAL_END)
		return width <= CONVENTIONAL_END - address;
	for(unsigned int i = 0; i < ALLOCATIONS; i++) {
		unsigned int base = allocations[i].address;
		unsigned int bytes = allocations[i].bytes;
		if(address >= base && address - base < bytes)
			return width <= bytes - (address - base);
	}
	return 0;
}

unsigned int dos_dpmi_address(unsigned short selector, unsigned int offset, unsigned int width)
{
	struct vm86_pm_descriptor *desc = descriptor(selector);
	if(!desc || !width || offset > desc->limit || width - 1 > desc->limit - offset)
		return BAD_ADDRESS;
	unsigned int address = desc->base + offset;
	return guest_range(address, width) ? address : BAD_ADDRESS;
}

int dos_dpmi_wide(unsigned short selector)
{
	struct vm86_pm_descriptor *desc = descriptor(selector);
	return desc && (desc->flags & VM86_PM_DEFAULT32);
}

int dos_dpmi_client32(void)
{
	return client32;
}

int dos_dpmi_fault(unsigned int address)
{
	return guest_range(address, 1);
}

static unsigned int new_selector(unsigned int count)
{
	if(!count || count > VM86_PM_DESCRIPTORS) return 0;
	for(unsigned int first = 0; first + count <= VM86_PM_DESCRIPTORS; first++) {
		unsigned int last = first;
		while(last < first + count && !dos_pm.descriptors[last].flags) last++;
		if(last != first + count) {
			first = last;
			continue;
		}
		for(unsigned int i = first; i < last; i++) {
			dos_pm.descriptors[i].limit = 0xffff;
			dos_pm.descriptors[i].base = 0;
			dos_pm.descriptors[i].flags = VM86_PM_PRESENT | VM86_PM_WRITE;
		}
		return VM86_PM_SELECTOR(first);
	}
	return 0;
}

static unsigned int real_selector(unsigned short segment, int code)
{
	unsigned int access = code ? VM86_PM_CODE : VM86_PM_WRITE;
	unsigned int base = (unsigned int)segment << 4;
	for(unsigned int i = 0; i < VM86_PM_DESCRIPTORS; i++) {
		struct vm86_pm_descriptor *desc = &dos_pm.descriptors[i];
		if(desc->base == base && desc->limit == 0xffff &&
		   desc->flags == (VM86_PM_PRESENT | access)) return VM86_PM_SELECTOR(i);
	}
	unsigned int selector = new_selector(1);
	struct vm86_pm_descriptor *desc = descriptor(selector);
	if(desc) {
		desc->base = base;
		desc->flags = VM86_PM_PRESENT | access;
	}
	return selector;
}

int dos_dpmi_start(struct vm86_state *cpu, unsigned short psp, unsigned short bios)
{
	if(!psp || psp >= 0xa000) return -1;
	client32 = cpu->eax & 1;
	for(unsigned int i = 0; i < VM86_PM_DESCRIPTORS; i++) {
		dos_pm.descriptors[i].flags = 0;
		dos_blocks[i] = 0;
	}
	for(unsigned int i = 0; i < sizeof(vectors) / sizeof(*vectors); i++) vectors[i].selector = 0;
	for(unsigned int i = 0; i < sizeof(exceptions) / sizeof(*exceptions); i++) exceptions[i].selector = 0;
	unsigned int code = real_selector(cpu->cs, 1);
	unsigned int stack = client32 ? new_selector(1) : real_selector(cpu->ss, 0);
	unsigned int data = real_selector(cpu->ds, 0);
	unsigned int extra = new_selector(1);
	default_code = real_selector(bios, 1);
	if(!code || !stack || !data || !extra || !default_code) return -1;
	struct vm86_pm_descriptor *psp_desc = descriptor(extra);
	psp_desc->base = (unsigned int)psp << 4;
	psp_desc->limit = 0xff;
	volatile unsigned short *environment = (volatile unsigned short *)(psp_desc->base + 0x2c);
	unsigned short segment = *environment;
	unsigned int selector = segment ? real_selector(segment, 0) : 0;
	if(segment && !selector) return -1;
	if(client32) {
		/* Use a separate 32-bit stack descriptor so IRET restores all
		 * of ESP. Its base and 64 KiB extent still match the DOS stack. */
		struct vm86_pm_descriptor *desc = descriptor(stack);
		desc->base = (unsigned int)cpu->ss << 4;
		desc->flags |= VM86_PM_DEFAULT32;
		cpu->esp &= 0xffff;
		descriptor(data)->flags |= VM86_PM_DEFAULT32;
	}
	psp_environment = environment;
	environment_segment = segment;
	*psp_environment = selector;
	cpu->cs = code;
	cpu->ss = stack;
	cpu->ds = data;
	cpu->es = extra;
	cpu->fs = cpu->gs = 0;
	cpu->eflags &= ~1U;
	dos_pm_active = 1;
	return 0;
}

void dos_dpmi_stop(void)
{
	if(psp_environment) *psp_environment = environment_segment;
	psp_environment = 0;
	for(unsigned int i = 0; i < ALLOCATIONS; i++) {
		if(allocations[i].bytes &&
		   !sys(SYS_munmap, allocations[i].address, allocations[i].bytes, 0))
			allocations[i].bytes = 0;
	}
	dos_pm_active = 0;
}

static void word(unsigned int *reg, unsigned int value)
{
	*reg = (*reg & 0xffff0000U) | (value & 0xffff);
}

static unsigned int double_word(unsigned int high, unsigned int low)
{
	return (high << 16) | (low & 0xffff);
}

static unsigned int user_limit(unsigned int base)
{
	unsigned int limit = PAGE_OFFSET - base - 1;
	/* A page-granular descriptor must end on the last byte of a page. */
	if(limit > 0xfffff) limit = ((limit + 1) & ~4095U) - 1;
	return limit;
}

static unsigned int free_extended_memory(void)
{
	unsigned int remaining = EXTENDED_BYTES;
	int free_slot = 0;
	for(unsigned int i = 0; i < ALLOCATIONS; i++) {
		remaining -= allocations[i].bytes;
		if(!allocations[i].bytes) free_slot = 1;
	}
	return free_slot ? remaining : 0;
}

static unsigned int allocate_memory(struct vm86_state *cpu)
{
	unsigned int bytes = double_word(cpu->ebx, cpu->ecx);
	if(!bytes) return 0x8021;
	if(bytes > free_extended_memory()) return 0x8012;
	for(unsigned int i = 0; i < ALLOCATIONS; i++) {
		if(allocations[i].bytes) continue;
		struct mmap map = {0, bytes, PROT_READ | PROT_WRITE | PROT_EXEC,
				  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0};
		unsigned int address = sys(SYS_old_mmap, (int)&map, 0, 0);
		if(address >= PAGE_OFFSET || !address) return 0x8013;
		allocations[i].address = address;
		allocations[i].bytes = (bytes + 4095) & ~4095U;
		word(&cpu->ebx, address >> 16);
		word(&cpu->ecx, address);
		word(&cpu->esi, 0);
		word(&cpu->edi, i + 1);
		return 0;
	}
	return 0x8013;
}

struct dos_pm_vector dos_dpmi_vector(unsigned int interrupt)
{
	return vectors[interrupt & 255];
}

struct dos_pm_vector dos_dpmi_default_vector(unsigned int interrupt)
{
	return (struct dos_pm_vector){DOS_DPMI_STUB_BASE + (interrupt & 255), default_code};
}

struct dos_real_call *dos_dpmi_real_call(struct vm86_state *cpu)
{
	unsigned int offset = client32 ? cpu->edi : cpu->edi & 0xffff;
	unsigned int address = dos_dpmi_address(cpu->es, offset, sizeof(struct dos_real_call));
	return address == BAD_ADDRESS ? 0 : (struct dos_real_call *)address;
}

unsigned int dos_dpmi_dos_call(struct vm86_state *cpu, struct dos_real_call *regs)
{
	unsigned int function = cpu->eax & 0xffff;
	unsigned int paragraphs = cpu->ebx & 0xffff;
	unsigned int selector = cpu->edx & 0xffff;
	unsigned int error = 0x8022;

	if(function != 0x0101 && (!paragraphs || (!client32 && paragraphs > 0x1000))) {
		error = 0x8021;
		goto fail;
	}
	if(function == 0x0100) {
		selector = new_selector(1);
		if(!selector) {
			error = 0x8011;
			goto fail;
		}
	} else if(!descriptor(selector) || !dos_blocks[selector >> 3]) {
		goto fail;
	} else if(function == 0x0101 && (selector == cpu->cs || selector == cpu->ss)) {
		goto fail;
	}

	*regs = (struct dos_real_call){0};
	regs->eax = function == 0x0100 ? 0x4800 : function == 0x0101 ? 0x4900 : 0x4a00;
	regs->ebx = paragraphs;
	regs->es = dos_blocks[selector >> 3];
	return selector;
fail:
	cpu->eflags |= 1;
	word(&cpu->eax, error);
	return 0;
}

void dos_dpmi_dos_result(struct vm86_state *cpu, const struct dos_real_call *regs,
			 unsigned int selector)
{
	struct vm86_pm_descriptor *desc = descriptor(selector);
	unsigned int function = cpu->eax & 0xffff;
	unsigned short *segment = &dos_blocks[selector >> 3];
	if(regs->flags & 1) {
		if(function == 0x0100) desc->flags = 0;
		cpu->eflags |= 1;
		word(&cpu->eax, regs->eax);
		word(&cpu->ebx, regs->ebx);
		return;
	}
	if(function == 0x0101) {
		*segment = 0;
		desc->flags = 0;
		if(cpu->ds == selector) cpu->ds = 0;
		if(cpu->es == selector) cpu->es = 0;
		if(cpu->fs == selector) cpu->fs = 0;
		if(cpu->gs == selector) cpu->gs = 0;
		return;
	}
	if(function == 0x0100) {
		*segment = regs->eax;
		desc->base = (unsigned int)*segment << 4;
		if(client32) desc->flags |= VM86_PM_DEFAULT32;
		word(&cpu->eax, *segment);
		word(&cpu->edx, selector);
	}
	desc->limit = ((cpu->ebx & 0xffff) << 4) - 1;
}

static unsigned int service(struct vm86_state *cpu)
{
	unsigned int function = cpu->eax & 0xffff;
	unsigned int bx = cpu->ebx & 0xffff, value, client_limit;
	struct vm86_pm_descriptor *desc = descriptor(bx);
	struct dos_pm_vector *vector;

	switch(function) {
	case 0x0000:
		value = new_selector(cpu->ecx & 0xffff);
		if(!value) return 0x8011;
		word(&cpu->eax, value);
		break;
	case 0x0001:
		if(!desc || dos_blocks[bx >> 3]) return 0x8022;
		if(bx == cpu->cs || bx == cpu->ss) return 0x8022;
		if(bx == cpu->ds) cpu->ds = 0;
		if(bx == cpu->es) cpu->es = 0;
		if(bx == cpu->fs) cpu->fs = 0;
		if(bx == cpu->gs) cpu->gs = 0;
		desc->flags = 0;
		break;
	case 0x0002:
		value = real_selector(bx, 0);
		if(!value) return 0x8011;
		word(&cpu->eax, value);
		break;
	case 0x0003: word(&cpu->eax, 8); break;
	case 0x0006:
		if(!desc) return 0x8022;
		word(&cpu->ecx, desc->base >> 16);
		word(&cpu->edx, desc->base);
		break;
	case 0x0007:
		if(!desc) return 0x8022;
		value = double_word(cpu->ecx, cpu->edx);
		if(value >= PAGE_OFFSET) return 0x8021;
		desc->base = value;
		if(desc->limit > user_limit(value)) desc->limit = user_limit(value);
		break;
	case 0x0008:
		if(!desc) return 0x8022;
		client_limit = double_word(cpu->ecx, cpu->edx);
		if(client_limit > 0xfffff) client_limit |= 0xfff;
		value = user_limit(desc->base);
		desc->limit = client_limit < value ? client_limit : value;
		break;
	case 0x0009:
		if(!desc || !(cpu->ecx & 0x10)) return 0x8022;
		desc->flags = VM86_PM_PRESENT | (cpu->ecx & 8 ? VM86_PM_CODE : 0) |
			(cpu->ecx & 2 ? VM86_PM_WRITE : 0) |
			(cpu->ecx & 0x4000 ? VM86_PM_DEFAULT32 : 0);
		break;
	case 0x0200:
	case 0x0201: {
		unsigned int address = (bx & 255) * 4;
		__asm__ volatile("" : "+r"(address)); /* The DOS IVT begins at linear zero. */
		volatile unsigned short *ptr = (volatile unsigned short *)address;
		if(function == 0x0200) {
			word(&cpu->edx, ptr[0]);
			word(&cpu->ecx, ptr[1]);
		} else {
			ptr[0] = cpu->edx;
			ptr[1] = cpu->ecx;
		}
		break;
	}
	case 0x0202: case 0x0203:
	case 0x0204: case 0x0205:
		if(function < 0x0204 && bx >= 32) return 0x8021;
		vector = function < 0x0204 ? &exceptions[bx] : &vectors[bx & 255];
		if(function & 1) {
			vector->selector = cpu->ecx;
			vector->offset = cpu->edx;
		} else {
			struct dos_pm_vector target = *vector;
			if(!target.selector && function == 0x0204)
				target = dos_dpmi_default_vector(bx);
			word(&cpu->ecx, target.selector);
			cpu->edx = target.offset;
		}
		break;
	case 0x0400:
		word(&cpu->eax, 0x005a);
		word(&cpu->ebx, 1);
		word(&cpu->ecx, 3);
		word(&cpu->edx, 0x0870);
		break;
	case 0x0500: {
		unsigned int offset = client32 ? cpu->edi : cpu->edi & 0xffff;
		unsigned int address = dos_dpmi_address(cpu->es, offset, 48);
		if(address == BAD_ADDRESS) return 0x8021;
		unsigned int *info = (unsigned int *)address;
		info[0] = free_extended_memory();
		for(unsigned int i = 1; i < 12; i++) info[i] = ~0U;
		break;
	}
	case 0x0501: return allocate_memory(cpu);
	case 0x0502:
		value = double_word(cpu->esi, cpu->edi);
		if(!value || value > ALLOCATIONS || !allocations[value - 1].bytes) return 0x8023;
		value--;
		if(sys(SYS_munmap, allocations[value].address, allocations[value].bytes, 0)) return 0x8023;
		allocations[value].bytes = 0;
		break;
	case 0x0600: case 0x0601: break; /* Client memory remains in its address space. */
	default: return 0x8001;
	}
	return 0;
}

int dos_dpmi_interrupt(struct vm86_state *cpu)
{
	unsigned int function = cpu->eax & 0xffff;
	if(function == 0x0300 || (function >= 0x0100 && function <= 0x0102))
		return function;
	unsigned int status = service(cpu);
	cpu->eflags &= ~1U;
	if(status) {
		cpu->eflags |= 1;
		word(&cpu->eax, status);
	}
	return 0;
}
