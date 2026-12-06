#ifndef CONSOLE_PLAN_H
#define CONSOLE_PLAN_H
#include "gfxabi.h"
/* Build COPY + FILL in order for a character-grid scroll region [top,bottom).
 * Pixel origin is (0,0). Colors are already packed for the current mode.
 * Output is unchanged on error. No pixel or logical text buffer writes here.
 * Caller must maintain authoritative text/cursor state and submit under lock. */
int c_scroll_plan(struct g_surface,g_u32 cols,g_u32 cellw,g_u32 cellh,g_u32 top,g_u32 bottom,g_u32 rows,int down,g_u32 bg,struct a_cmd out[2],g_u32 *count);
#endif
