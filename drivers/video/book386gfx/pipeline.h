#ifndef PIPELINE_H
#define PIPELINE_H
#include "gfx2d.h"
#include "damage.h"
#ifndef P_SLOTS
#define P_SLOTS 16u
#endif
#if P_SLOTS < 1 || P_SLOTS > 16
#error P_SLOTS must be 1..16
#endif
#define P_GLYPH_BYTES 128u
#ifndef P_CACHE_MAX
#define P_CACHE_MAX 64u
#endif
#if P_CACHE_MAX < 1 || P_CACHE_MAX > 64
#error P_CACHE_MAX must be 1..64
#endif
#define P_COPY 1u
#define P_FILL 2u
#define P_GLYPH 3u
#define P_LINE 4u
#define P_SPRITE 5u
/* A fence belongs to one initialized pipeline and recovery epoch. */
struct p_fence { g_u32 epoch,seq; };
struct p_cmd { g_u32 op; struct g_rect r; g_u32 dx,dy,fg,bg,rop,transparent; g_u8 glyph[P_GLYPH_BYTES]; int x0,y0,x1,y1; };
/* Optional bounded synchronous glyph backend. G_UNSUPPORTED must leave device and VRAM unchanged; G_OK means complete and idle. Other returns invalidate output. Integrator must verify actual hardware. */
typedef int (*p_mono_fn)(void *,struct g_surface,const struct p_cmd *);
struct p_bank { struct g_bank io; g_u32 selected; int valid; };
struct p_glyph { g_u32 op,fg,bg,w,h; g_u8 bits[P_GLYPH_BYTES]; int valid; };
struct p_queue { struct g_engine *hw; struct g_surface s; struct p_bank bank; struct p_cmd q[P_SLOTS]; g_u32 head,count,epoch,issued,done,row,row_pos,flight_rows; int flight,leased,state,hw_enabled; g_u32 cache_count,cache_next,cache_w,cache_h,cache_cols,cache_slot,cache_row; struct p_glyph cache[P_CACHE_MAX]; struct g_surface cache_s; g_u32 page_other,cursor_base,cursor_bytes; int page_active,cursor_visible,cursor_dirty; int lx,ly,ldx,ldy,lsx,lsy,lerr; int line_started; g_u32 line_left; p_mono_fn mono; void *mono_ctx; struct d_tracker *damage; g_u32 min_copy_bytes,min_fill_bytes; g_u32 comp_base,comp_bytes; };
/* Optional caller-owned tracker, valid until detached; attach/take only idle.
 * Render target changes invalidate the whole tracker. Take clears accumulated
 * damage only after all commands complete. Direct access marks full damage. */
int p_damage_config(struct p_queue *,struct d_tracker *);
int p_damage_take(struct p_queue *,struct d_tracker *);
void p_damage_full(struct p_queue *);
/* UINT_MAX disables that hardware path. Zero preserves the V8 thresholds.
 * Configuration must be idle; cached glyphs are independent. */
int p_tune(struct p_queue *,g_u32 min_copy_bytes,g_u32 min_fill_bytes);
int p_init(struct p_queue *,struct g_engine *,struct g_bank,struct g_surface,int);
/* Reserve fixed tiles in rows [visible.height, hw.height). Caller owns all VRAM. */
int p_cache_region(struct p_queue *,g_u32 base,g_u32 bytes,g_u32 tilew,g_u32 tileh,g_u32 maxslots);
int p_cache_enable(struct p_queue *,g_u32 tilew,g_u32 tileh,g_u32 maxslots);
int p_sprite_clipped(struct p_queue *,int x,int y,g_u32 w,g_u32 h,g_u32 pitch,const g_u8 *,g_u32 bytes,g_u32 key,g_u32 transparent,g_u32 rop,struct p_fence *);
int p_validate(const struct p_queue *,const struct p_cmd *);
int p_mono_config(struct p_queue *,void *,p_mono_fn);
int p_submit(struct p_queue *,const struct p_cmd *,struct p_fence *);
int p_pump(struct p_queue *,g_u32 now,g_u32 budget);
int p_status(const struct p_queue *,struct p_fence);
int p_begin_direct(struct p_queue *);
int p_end_direct(struct p_queue *);
int p_rebuilt(struct p_queue *); /* caller has reconstructed screen from authoritative state */
int p_region_ok(const struct p_queue *,g_u32 base,g_u32 bytes);
/* Internal leased compositor helper; not a public userspace ABI. */
int p_window_glyph_step(struct p_queue *,struct g_surface,const struct p_cmd *,g_u32,g_u32 *,int *,int *);
int p_xfer(struct p_bank *,g_u32,g_u8 *,g_u32,int);
#endif
