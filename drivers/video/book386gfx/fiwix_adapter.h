#ifndef FIWIX_ADAPTER_H
#define FIWIX_ADAPTER_H
#include "scheduler.h"
#include "compositor.h"
/* Mockable integration boundary, not real Fiwix kernel glue. Single external
 * serialization gate for every operation except the existing IRQ wake hook.
 * No mmap or raw user pointer is accepted. Trusted desktop caller must use
 * this adapter and the compositor APIs only, never bypass the device gate. */
enum { K_CONSOLE, K_DESKTOP, K_FAILED, K_LEAVING, K_STOPPED };
struct k_video {struct v_sched v;struct c_comp c;int mode;struct p_pages pages;g_u32 original;int rebuild_console;};
int k_init(struct k_video *,struct p_queue *,struct v_ops,g_u32 owner);
int k_batch(struct k_video *,g_u32 owner,g_u32 gen,const struct a_cmd *,g_u32 count,struct a_fence *);
int k_scroll(struct k_video *,g_u32 owner,g_u32 gen,g_u32 cols,g_u32 cw,g_u32 ch,g_u32 top,g_u32 bottom,g_u32 rows,int down,g_u32 bg,struct a_fence *);
int k_switch(struct k_video *,g_u32 owner);
int k_work(struct k_video *,g_u32 now,g_u32 budget);
/* Single-buffered only, console snapshot through existing platform callbacks.
 * The same owner retains the device; console submissions are blocked. */
int k_enter_desktop(struct k_video *,g_u32 owner,g_u32 gen,g_u32 base,g_u32 bytes,g_u32 bg,g_u32 threshold);
int k_leave_desktop(struct k_video *,g_u32 owner,g_u32 gen);
/* Reconstruct from authoritative console state instead of a VRAM snapshot. */
int k_enter_desktop_ex(struct k_video *,g_u32,g_u32,g_u32,g_u32,g_u32,g_u32,int,g_u32,g_u32,void *,int (*)(void *,g_u32));
int k_present(struct k_video *,g_u32,g_u32);
int k_shutdown(struct k_video *,g_u32,g_u32);
#endif
