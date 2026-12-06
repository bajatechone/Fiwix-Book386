#ifndef HWPROFILE_H
#define HWPROFILE_H
#include "gfx2d.h"
/* A profile is a trusted, independently verified kernel-owned table, NOT a
 * userspace ABI. No default Cirrus IDs, clock recipes or MMIO offsets supplied. */
#define H_MAX_REGS 64u
#define H_BANK 1u
#define H_BLT 2u
#define H_CURSOR 4u
#define H_FLIP 8u
#define H_MMIO 16u
#define H_MODE 32u
struct h_rule {g_u32 reg; g_u8 mask;}; /* stable, readable, reversible bits only */
struct h_profile {g_u32 idreg; g_u8 idmask,idvalue; g_u32 caps,vram,depths,maxpitch,maxw,maxh; const struct h_rule *rules; g_u32 nrules;};
struct h_dev {struct g_io io; const struct h_profile *profile; int state;};
struct h_patch {g_u32 reg; g_u8 mask,value;};
/* Caller holds exclusive display/register ownership, engine idle; ID read must
 * be nondestructive in current mode. Unverified profile = no write access. */
int h_probe(struct h_dev *,struct g_io,const struct h_profile *,int verified);
/* No side-effect, write-only, W1C, PLL strobe, unlock or reset registers allowed.
 * Caller blanks display if needed and prevents interrupts changing registers.
 * Successful rollback returns G_BAD; failed rollback permanently poisons dev. */
int h_transaction(struct h_dev *,const struct h_patch *,g_u32 n);
struct h_mode {g_u32 w,h,bits,pitch,base,phys,aperture,gran,maxbank,pages; int linear;};
#define H_D8 1u
#define H_D15 2u
#define H_D16 4u
#define H_D24 8u
#define H_D32 16u
int h_mode_check(const struct h_dev *,const struct h_mode *,g_u32 *bytes);
/* Generic PLL equation ref*n/(m*2^post), not a Cirrus encoding or recommendation.
 * All values kHz; limits constrained to avoid 64-bit helpers on i386. */
struct h_clock_limits {g_u32 ref,nmin,nmax,mmin,mmax,postmask,vcomin,vcomax;};
struct h_clock {g_u32 n,m,post,khz,err_floor,err_rem,err_den;};
int h_clock_plan(const struct h_clock_limits *,g_u32 target,struct h_clock *);
/* Byte MMIO mapping supplied only from independently verified hardware docs.
 * No fallback/retry on an ambiguous failed register write. */
#define H_READ 1u
#define H_WRITE 2u
struct h_mmio_entry {g_u32 reg,offset,access;};
struct h_mmio {const struct h_dev *dev; volatile g_u8 *window; g_u32 phys,bytes; const struct h_mmio_entry *map; g_u32 n; int enabled;};
int h_mmio_init(struct h_mmio *,const struct h_dev *,volatile g_u8 *,g_u32 phys,g_u32 bytes,const struct h_mmio_entry *,g_u32 n);
int h_mmio_read(void *,g_u32,g_u8 *);
int h_mmio_write(void *,g_u32,g_u8);
#endif
