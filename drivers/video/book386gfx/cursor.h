#ifndef P_CURSOR_H
#define P_CURSOR_H
#include "pipeline.h"
#define P_CURSOR_MAX 1024u
/* Canonical AND/XOR, MSB first, whole AND plane followed by XOR plane.
 * Backend must independently validate/translate this encoding for its hardware.
 * apply(visible=0) hides; visible=1 commits base, size, x, y. No pending return.
 * Caller serializes cursor and pipeline and owns all register/VRAM access. */
struct p_cursor {struct p_queue *q; void *ctx; int (*apply)(void *,g_u32,g_u32,g_u32,g_u32,int); g_u32 base,size,bytes; g_u8 resident[P_CURSOR_MAX]; int valid;};
int p_cursor_init(struct p_cursor *,struct p_queue *,g_u32 base,g_u32 size,g_u32 alignment,void *,int (*)(void *,g_u32,g_u32,g_u32,g_u32,int));
int p_cursor_hide(struct p_cursor *);
int p_cursor_update(struct p_cursor *,int x,int y,g_u32 hotx,g_u32 hoty,const g_u8 *planes,g_u32 len);
#endif
