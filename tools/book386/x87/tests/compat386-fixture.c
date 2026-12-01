/* Experimental i386 userspace CMPXCHG emulation for Fiwix.
 * Distributed under the terms of the Fiwix License.
 * Uniprocessor only; ordinary private RAM, not MMIO or shared mappings.
 */
#include <fiwix/config.h>
#ifdef CONFIG_386_COMPAT
#include <fiwix/asm.h>
#include <fiwix/mm.h>
#include <fiwix/sigcontext.h>
#include <fiwix/segments.h>

/* mm/fault.c: resolve/check ordinary user pages before privileged access. */
int compat386_prepare_user_page(unsigned int, int, struct sigcontext *);
int compat386_user_page_ready(unsigned int, int);

#define F_CF 0x001U
#define F_PF 0x004U
#define F_AF 0x010U
#define F_ZF 0x040U
#define F_SF 0x080U
#define F_OF 0x800U
#define F_ARITH (F_CF | F_PF | F_AF | F_ZF | F_SF | F_OF)

struct decoder {
	struct sigcontext *sc;
	unsigned int len;
	int nofault;
};

/* Return -1 on unreadable code; caller never advances EIP on failure. */
static int fetch(struct decoder *d)
{
	unsigned int a, flags;
	int b;
	if(d->len >= 15 || d->sc->eip >= PAGE_OFFSET ||
	   d->len >= PAGE_OFFSET - d->sc->eip) {
		return -1;
	}
	a = d->sc->eip + d->len;
	/* Common path: already present instruction page. No demand paging or
	 * COW during speculative x87 batching. Recheck after resolving a fault. */
	SAVE_FLAGS(flags); CLI();
	if(!compat386_user_page_ready(a, 0)) {
		RESTORE_FLAGS(flags);
		if(d->nofault || compat386_prepare_user_page(a, 0, d->sc)) return -1;
		SAVE_FLAGS(flags); CLI();
		if(!compat386_user_page_ready(a, 0)) {
			RESTORE_FLAGS(flags);
			return -1;
		}
	}
	b = *(volatile unsigned char *)a;
	RESTORE_FLAGS(flags);
	d->len++;
	return b;
}

static int fetch32(struct decoder *d, unsigned int *out)
{
	unsigned int a, flags, v;
	int i, b;
	if(d->len > 11 || d->sc->eip >= PAGE_OFFSET ||
	   d->len + 4 > PAGE_OFFSET - d->sc->eip) return -1;
	a = d->sc->eip + d->len;
	if((a & PAGE_MASK) == ((a + 3) & PAGE_MASK)) {
		SAVE_FLAGS(flags); CLI();
		if(!compat386_user_page_ready(a, 0)) {
			RESTORE_FLAGS(flags);
			if(d->nofault || compat386_prepare_user_page(a, 0, d->sc)) return -1;
			SAVE_FLAGS(flags); CLI();
			if(!compat386_user_page_ready(a, 0)) { RESTORE_FLAGS(flags); return -1; }
		}
		__builtin_memcpy(&v, (const void *)a, 4);
		RESTORE_FLAGS(flags);
		d->len += 4; *out = v; return 0;
	}
	v = 0;
	for(i = 0; i < 4; i++) {
		if((b = fetch(d)) < 0) return -1;
		v |= (unsigned int)b << (8 * i);
	}
	*out = v; return 0;
}

static unsigned int reg32(struct sigcontext *s, int r)
{
	switch(r) {
		case 0: return s->eax;
		case 1: return s->ecx;
		case 2: return s->edx;
		case 3: return s->ebx;
		case 4: return s->oldesp; /* PUSHA's ESP is not userspace ESP */
		case 5: return s->ebp;
		case 6: return s->esi;
		default: return s->edi;
	}
}

static void set32(struct sigcontext *s, int r, unsigned int v)
{
	switch(r) {
		case 0: s->eax = v; break;
		case 1: s->ecx = v; break;
		case 2: s->edx = v; break;
		case 3: s->ebx = v; break;
		case 4: s->oldesp = v; break;
		case 5: s->ebp = v; break;
		case 6: s->esi = v; break;
		case 7: s->edi = v; break;
	}
}

static unsigned int width_mask(int n)
{
	return n == 1 ? 0xffU : (n == 2 ? 0xffffU : 0xffffffffU);
}

static unsigned int reg_get(struct sigcontext *s, int r, int n)
{
	if(n == 1 && r >= 4) return (reg32(s, r - 4) >> 8) & 0xffU;
	return reg32(s, r) & width_mask(n);
}

static void reg_set(struct sigcontext *s, int r, int n, unsigned int v)
{
	unsigned int mask = width_mask(n);
	if(n == 1 && r >= 4) {
		r -= 4;
		set32(s, r, (reg32(s, r) & ~0xff00U) | ((v & 0xffU) << 8));
	} else {
		set32(s, r, (reg32(s, r) & ~mask) | (v & mask));
	}
}

/* All 32-bit ModR/M and SIB effective addresses, including signed disp8. */
static int effective_address(struct decoder *d, int m, unsigned int *out)
{
	int mod = m >> 6, rm = m & 7, sib, base, index, b;
	unsigned int a = 0, disp;
	int no_base = 0;
	if(rm == 4) {
		if((sib = fetch(d)) < 0) return -1;
		base = sib & 7;
		index = (sib >> 3) & 7;
		if(index != 4) a = reg32(d->sc, index) << (sib >> 6);
		no_base = (mod == 0 && base == 5);
		if(!no_base) a += reg32(d->sc, base);
	} else {
		no_base = (mod == 0 && rm == 5);
		if(!no_base) a = reg32(d->sc, rm);
	}
	if(mod == 2 || no_base) {
		if(fetch32(d, &disp)) return -1;
		a += disp;
	} else if(mod == 1) {
		if((b = fetch(d)) < 0) return -1;
		a += (unsigned int)(b < 128 ? b : b - 256);
	}
	*out = a;
	return 0;
}

/* CMP flags for accumulator - destination, without executing a 486 opcode. */
static unsigned int compare_flags(unsigned int a, unsigned int b, int n)
{
	unsigned int mask = width_mask(n), sign = (mask >> 1) + 1;
	unsigned int r = (a - b) & mask, f = 0, p, i;
	if(a < b) f |= F_CF;
	if(!r) f |= F_ZF;
	if(r & sign) f |= F_SF;
	if((a ^ b ^ r) & 0x10U) f |= F_AF;
	if((a ^ b) & (a ^ r) & sign) f |= F_OF;
	p = r & 0xffU;
	for(i = 4; i; i >>= 1) p ^= p >> i;
	if(!(p & 1)) f |= F_PF;
	return f;
}

/* Return 1 = emulated, 0 = unsupported (SIGILL), -1 = memory fault.
 * Only user-mode protected-mode flat segments. No address-size/segment
 * overrides, debug single stepping, VM86 or other #UD instructions.
 */
int compat386_emulate(struct sigcontext *s)
{
	struct decoder d;
	int b, op, m, n, lock = 0, word = 0, r, i, mem;
	unsigned int a = 0, end = 0, old, acc, src, flags, arithmetic, value;
	volatile unsigned char *p;
	if((s->cs & 0xffffU) != (USER_CS | USER_PL) ||
	   (s->eflags & (0x20000U | 0x100U))) return 0;
	d.sc = s;
	d.len = 0;
	d.nofault = 0;
	for(;;) {
		if((b = fetch(&d)) < 0) return 0;
		if(b == 0xf0 && !lock) lock = 1;
		else if(b == 0x66 && !word) word = 1;
		else break;
	}
	if(b != 0x0f || (op = fetch(&d)) < 0 || (op != 0xb0 && op != 0xb1)) return 0;
	if((m = fetch(&d)) < 0) return 0;
	n = op == 0xb0 ? 1 : (word ? 2 : 4);
	mem = (m >> 6) != 3;
	if(lock && !mem) return 0;
	r = m & 7;
	if(mem) {
		if((s->ds & 0xffffU) != (USER_DS | USER_PL) ||
		   (s->oldss & 0xffffU) != (USER_DS | USER_PL)) return 0;
		if(effective_address(&d, m, &a)) return 0;
		if(a >= PAGE_OFFSET || (unsigned int)n > PAGE_OFFSET - a) return -1;
		end = a + n - 1;
		/* Fault in pages / resolve COW before entering the atomic section. */
		if(compat386_prepare_user_page(a, 1, s) ||
		   ((a & PAGE_MASK) != (end & PAGE_MASK) && compat386_prepare_user_page(end, 1, s))) return -1;
	}
	acc = reg_get(s, 0, n);
	src = reg_get(s, (m >> 3) & 7, n);
	SAVE_FLAGS(flags); CLI();
	if(mem) {
		/* Recheck the VMA and both PTEs with interrupts disabled. */
		if(!compat386_user_page_ready(a, 1) || !compat386_user_page_ready(end, 1)) {
			RESTORE_FLAGS(flags);
			return -1;
		}
		p = (volatile unsigned char *)a;
		old = 0;
		for(i = 0; i < n; i++) old |= (unsigned int)p[i] << (i * 8);
	} else old = reg_get(s, r, n);
	arithmetic = compare_flags(acc, old, n);
	if(mem) {
		/* CMPXCHG performs a write cycle even when comparison fails. */
		value = acc == old ? src : old;
		for(i = 0; i < n; i++) p[i] = (unsigned char)(value >> (i * 8));
	} else if(acc == old) reg_set(s, r, n, src);
	if(acc != old) reg_set(s, 0, n, old);
	s->eflags = (s->eflags & ~F_ARITH) | arithmetic;
	s->eip += d.len;
	RESTORE_FLAGS(flags);
	return 1;
}
#include "math387.inc"
int test_fast(int op,const extFloat80_t *a,const extFloat80_t *b,extFloat80_t *z){return m_fast_arith(op,a,b,z);}
#endif /* CONFIG_386_COMPAT */
#if defined(CONFIG_MATH_EMULATION) && !defined(CONFIG_MATH_NO_HOT_BATCH) && !defined(CONFIG_MATH_NO_FAST_ARITH) && !defined(CONFIG_MATH_NO_BATCH)
int test_hot(int op,const extFloat80_t *a,const extFloat80_t *b,extFloat80_t *z){return m_hot_arith(op,a,b,z);}
#endif

#if defined(CONFIG_MATH_EMULATION) && !defined(CONFIG_MATH_NO_HOT_BATCH) && !defined(CONFIG_MATH_NO_FAST_ARITH) && !defined(CONFIG_MATH_NO_BATCH)
int test_plan_exact(int op,const extFloat80_t *a,const extFloat80_t *b,extFloat80_t *z){return m_plan_exact(op,a->signif,a->signExp,b->signif,b->signExp,z);}
#endif
#if defined(CONFIG_MATH_EMULATION) && !defined(CONFIG_MATH_NO_BRIDGE) && !defined(CONFIG_MATH_NO_HOT_BATCH) && !defined(CONFIG_MATH_NO_FAST_ARITH) && !defined(CONFIG_MATH_NO_BATCH)
int test_bridge(struct sigcontext *sc){return m_bridge(sc);}
#endif
