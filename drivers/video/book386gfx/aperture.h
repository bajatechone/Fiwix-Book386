#ifndef P_APERTURE_H
#define P_APERTURE_H
#include "gfx2d.h"
/* The caller provides an already mapped aperture and verified bank selector.
 * Width is the maximum supported aperture access width in bytes (1/2/4).
 * No I/O permissions, mappings, or Cirrus register assumptions are made here. */
struct p_aperture {void *ctx; int (*select_bank)(void *,g_u32); g_u8 *window; g_u32 bytes,width;};
int p_aperture_bank(struct p_aperture *,g_u32 vram,g_u32 gran,g_u32 maxbank,struct g_bank *);
#endif
