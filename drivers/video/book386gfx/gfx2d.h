#ifndef GFX2D_H
#define GFX2D_H
typedef unsigned int g_u32;
typedef unsigned char g_u8;
enum { G_OK=0, G_PENDING=1, G_BAD=-1, G_BUSY=-2, G_REDRAW=-3, G_FAULT=-4, G_UNSUPPORTED=-5 };
enum { G_READY, G_ACTIVE, G_NEEDS_REDRAW, G_DEAD };
/* Caller owns serialization (including interrupt/VT and direct VRAM access).
 * Transport must report completion and reject or report I/O failures. */
struct g_io { void *ctx; int (*wr)(void *,g_u32,g_u8); int (*rd)(void *,g_u32,g_u8 *); };
struct g_surface { g_u32 width,height,pitch,bpp,base,limit; };
struct g_rect { g_u32 x,y,w,h; };
struct g_engine { struct g_io io; struct g_surface s; g_u32 state,timeout,deadline; g_u32 src,dst,sp,dp,w,h,remaining_y,remaining_x,band,cols; int reverse; g_u32 rop_mask; g_u8 rop_codes[16], active_rop; };
int g_init(struct g_engine *,struct g_io,struct g_surface,g_u32 timeout);
int g_rop_config(struct g_engine *,g_u32 mask,const g_u8 codes[16]);
int g_rop_copy(struct g_engine *,struct g_rect,g_u32 dx,g_u32 dy,g_u32 truth,g_u32 now);
int g_copy_between(struct g_engine *,struct g_surface,struct g_surface,struct g_rect,g_u32 dx,g_u32 dy,g_u32 now);
int g_copy(struct g_engine *,struct g_rect,g_u32 dx,g_u32 dy,g_u32 now);
int g_poll(struct g_engine *,g_u32 now);
int g_redrawn(struct g_engine *);
/* Bank callback copies bytes to/from a mapped window. Bank is expressed in granularity units. */
struct g_bank { void *ctx; g_u32 size,window,gran,maxbank; int (*select)(void *,g_u32); int (*read)(void *,g_u32,g_u8 *,g_u32); int (*write)(void *,g_u32,const g_u8 *,g_u32); };
int g_transfer(struct g_bank *,g_u32 off,g_u8 *,g_u32 len,int write);
/* ROP4 truth table: bit (source_bit*2 + destination_bit). COPY=12, XOR=6. */
g_u32 g_rop(g_u32 src,g_u32 dst,g_u32 truth);
int g_swrect(struct g_bank *,struct g_surface,struct g_rect,g_u32 color,g_u32 truth);
int g_clip(int,int,g_u32,g_u32,g_u32,g_u32,struct g_rect *,g_u32 *,g_u32 *);
int g_cpu_access(const struct g_engine *,int rebuild);
#endif
