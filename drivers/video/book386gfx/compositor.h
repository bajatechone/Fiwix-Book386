#ifndef COMPOSITOR_H
#define COMPOSITOR_H
#include "pipeline.h"
#include "pages.h"
#define C_WINDOWS 8u
#define C_UPLOAD_MAX 512u
#define C_GLYPH_BATCH 2u
#define C_DRAW_MAX 16u
struct c_draw {struct g_rect r;g_u32 color;};
#define C_TEXT_MAX (C_UPLOAD_MAX / 16u)
/* Trusted process-context caller owns the common device gate. No raw user
 * mappings, concurrent VT changes, or external writes to the reserved pool.
 * Surfaces use target format and independently packed pitch. Color-key optional. */
struct c_window {struct g_surface s; int x,y; g_u32 used,visible,keyed,key;};
struct c_comp {struct p_queue *q; struct g_surface target; struct d_tracker damage,other_damage; struct c_window win[C_WINDOWS]; g_u32 z[C_WINDOWS],count,base,bytes,bg,threshold; g_u32 region,x,y,band,run,row; int owner,active,flight,double_buffer,overlay,cursor_span; int cursor_x,cursor_y,cursor_on; g_u8 cursor_bits[64]; struct g_surface move_src,move_dst; struct g_rect move_rect,move_fill; g_u32 move_dx,move_dy,move_row,move_id,move_mask,move_next,move_color,move_fill_row; int move_started; g_u32 upload_pos,fill_rows; union {g_u8 upload_data[C_UPLOAD_MAX]; struct p_cmd glyph_batch[C_GLYPH_BATCH]; struct c_draw draw[C_DRAW_MAX];}; g_u32 glyph_count,glyph_index;};
int c_init(struct c_comp *,struct p_queue *,g_u32 base,g_u32 bytes,g_u32 bg,g_u32 threshold);
int c_close(struct c_comp *);
/* Allocates and clears an initially hidden window. No dynamic allocation. */
int c_create(struct c_comp *,g_u32 w,g_u32 h,g_u32 *id);
/* On G_PENDING pump compaction, then retry with the same dimensions. */
int c_create_auto(struct c_comp *,g_u32 w,g_u32 h,g_u32 *id);
/* Disjoint destination required; G_BUSY leaves original surface intact. */
int c_resize(struct c_comp *,g_u32 id,g_u32 w,g_u32 h,g_u32 color);
/* In-place packed resize: G_BUSY if adjacent space is insufficient.
 * Fault may destroy the old contents; reconstruction is mandatory. */
int c_resize_inplace(struct c_comp *,g_u32 id,g_u32 w,g_u32 h,g_u32 color);
/* Prefer in-place, then fall back to the disjoint V15 resize. */
int c_resize_best(struct c_comp *,g_u32 id,g_u32 w,g_u32 h,g_u32 color);
int c_remove(struct c_comp *,g_u32 id);
int c_place(struct c_comp *,g_u32 id,int x,int y,int visible);
/* Key compares the packed pixel (low bpp bytes). */
int c_key(struct c_comp *,g_u32 id,int enabled,g_u32 key);
/* 16x16 cursor, 32-byte AND plane followed by 32-byte XOR plane, MSB first.
 * Coordinates are top-left; bits are copied. Hide accepts NULL. */
int c_soft_cursor(struct c_comp *,int x,int y,int visible,const g_u8 *bits);
int c_raise(struct c_comp *,g_u32 id);
/* Kernel-owned immutable source, byte stride and extent validated. */
int c_upload(struct c_comp *,g_u32 id,struct g_rect,const g_u8 *,g_u32 pitch,g_u32 bytes);
/* Bounded, exclusive off-screen operations. Return G_PENDING and pump with
 * c_pump; no user pointers retained. COPY has memmove semantics for same window.
 * Scroll operates on the given rectangle; positive dy moves pixels down.
 * Compaction relocates packed surfaces, retaining stable window IDs. */
/* Snapshot a tile at admission; caller can immediately reuse the source.
 * Each pump unit transfers at most 128 bytes. Larger images use multiple tiles. */
int c_upload_async(struct c_comp *,g_u32 id,struct g_rect,const g_u8 *,g_u32 pitch,g_u32 bytes);
/* COPY fill: seed one row, replicate in VRAM when supported. */
/* Atomic admission of up to two COPY glyphs into one window. */
int c_glyph_batch(struct c_comp *,g_u32 id,const struct p_cmd *,g_u32 count);
/* Fixed 8x16 cells. Snapshot count glyph bitmaps (16 bytes each), not a font
 * pointer. Trusted caller provides immutable source during admission. */
int c_text_run(struct c_comp *,g_u32 id,g_u32 x,g_u32 y,g_u32 count,
               g_u32 fg,g_u32 bg,g_u32 transparent,const g_u8 *bits,g_u32 bytes);
/* Opaque COPY repeating tile, anchored at the destination rectangle origin.
 * Tile dimensions 1..8; source pitch and extent validated, snapshotted.
 * Each software work unit writes at most 128 bytes. */
int c_pattern(struct c_comp *,g_u32 id,struct g_rect,g_u32 tw,g_u32 th,
              const g_u8 *bits,g_u32 pitch,g_u32 bytes);
/* Validate and snapshot an ordered batch of COPY rectangles under one lease. */
int c_draw_batch(struct c_comp *,g_u32 id,const struct c_draw *,g_u32 count);
int c_border(struct c_comp *,g_u32 id,struct g_rect,g_u32 thickness,g_u32 light,g_u32 dark);
int c_fill(struct c_comp *,g_u32 id,struct g_rect,g_u32 color);
int c_pixcopy(struct c_comp *,g_u32 src,g_u32 dst,struct g_rect,g_u32 dx,g_u32 dy);
int c_scroll(struct c_comp *,g_u32 id,struct g_rect,int dy,g_u32 color);
int c_compact(struct c_comp *);
int c_begin(struct c_comp *);
int c_pump(struct c_comp *,g_u32 now,g_u32 budget);
/* With pages initialized first, caller presents exclusively through c_present.
 * No external drawing into either page; call c_invalidate after reconstruction. */
int c_present(struct c_comp *,struct p_pages *);
void c_invalidate(struct c_comp *);
#endif
