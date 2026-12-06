#ifndef G_DAMAGE_H
#define G_DAMAGE_H
#include "gfx2d.h"
#define D_SLOTS 8u
/* Conservative render-target damage, not a hardware cursor or scanout log. */
struct d_tracker {g_u32 width,height,count;struct g_rect rect[D_SLOTS];};
int d_init(struct d_tracker *,g_u32,g_u32);
void d_full(struct d_tracker *);
int d_add(struct d_tracker *,struct g_rect);
/* Minimum byte count for hw to win, given fixed extra setup cost and net
 * per-byte savings in the SAME fixed-point units. Zero savings disables hw.
 * Tie is allowed. No physical clock assumption. */
g_u32 d_threshold(g_u32 setup,g_u32 savings);
#endif
