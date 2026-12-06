#ifndef GFX_SCHEDULER_H
#define GFX_SCHEDULER_H
#include "gfxabi.h"
/* All calls except v_irq_notify execute in process/bottom-half context under
 * ONE external sleepable serialization gate. Do not disable IRQs across them.
 * Timer IRQ only posts a wakeup via an independent IRQ-safe platform hook.
 * No direct access to the underlying queue/session while scheduler owns it.
 * Callbacks cannot reenter the scheduler. save/restore/rebuild execute with
 * exclusive VRAM access and must not alter queue geometry or display mode. */
enum { V_RUNNING, V_DRAINING, V_FAILED };
struct v_ops {void *ctx; int (*hide)(void *); int (*save)(void *,g_u32); int (*restore)(void *,g_u32); int (*rebuild)(void *,g_u32);};
struct v_sched {struct a_session a;struct v_ops ops;g_u32 state,target,gen;};
int v_init(struct v_sched *,struct p_queue *,struct v_ops,g_u32 owner);
int v_batch(struct v_sched *,g_u32,g_u32,const struct a_cmd *,g_u32,struct a_fence *);
int v_switch(struct v_sched *,g_u32 next);
int v_work(struct v_sched *,g_u32 now,g_u32 budget);
int v_direct_begin(struct v_sched *,g_u32,g_u32);
int v_direct_end(struct v_sched *,g_u32,g_u32);
int v_status(const struct v_sched *,g_u32,g_u32,struct a_fence);
/* IRQ hook never polls the graphics engine or touches queue memory. Platform
 * must coalesce wakeups and keep hook context alive until IRQ teardown. */
void v_irq_notify(void (*wake)(void *),void *ctx);
#endif
