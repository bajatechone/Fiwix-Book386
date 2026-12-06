#include "scheduler.h"
static int poison(struct v_sched *v){struct p_queue *q=v->a.q;v->state=V_FAILED;q->state=G_DEAD;p_damage_full(q);q->bank.valid=0;q->cursor_dirty=1;if(q->hw_enabled)q->hw->state=G_DEAD;return G_FAULT;}
int v_init(struct v_sched *v,struct p_queue *q,struct v_ops ops,g_u32 owner){int rc;if(!v||!q||!owner||!ops.hide||!ops.save||!ops.restore||!ops.rebuild)return G_BAD;if((rc=a_init(&v->a,q)))return rc;if((rc=a_claim(&v->a,owner,&v->gen)))return rc;v->ops=ops;v->state=V_RUNNING;v->target=0;return G_OK;}
int v_batch(struct v_sched *v,g_u32 o,g_u32 g,const struct a_cmd *a,g_u32 n,struct a_fence *f){if(!v)return G_BAD;if(v->state!=V_RUNNING)return v->state==V_FAILED?G_FAULT:G_BUSY;return a_batch(&v->a,o,g,a,n,f);}
int v_direct_begin(struct v_sched *v,g_u32 o,g_u32 g){if(!v)return G_BAD;if(v->state!=V_RUNNING)return v->state==V_FAILED?G_FAULT:G_BUSY;return a_direct_begin(&v->a,o,g);}
int v_direct_end(struct v_sched *v,g_u32 o,g_u32 g){if(!v)return G_BAD;if(v->state==V_FAILED)return G_FAULT;return a_direct_end(&v->a,o,g);}
int v_status(const struct v_sched *v,g_u32 o,g_u32 g,struct a_fence f){if(!v)return G_BAD;if(v->state==V_FAILED)return G_FAULT;return a_status(&v->a,o,g,f);}
int v_switch(struct v_sched *v,g_u32 next){if(!v||!next)return G_BAD;if(v->state==V_FAILED)return G_FAULT;if(v->state!=V_RUNNING||v->a.direct||v->a.q->leased)return G_BUSY;if(next==v->a.owner)return G_OK;if(v->a.generation==~0u)return G_UNSUPPORTED;v->target=next;v->state=V_DRAINING;return G_PENDING;}
static int recover(struct v_sched *v){struct p_queue *q=v->a.q;/* No replay: caller owns authoritative screen state. */if(q->leased||v->a.direct||(q->hw_enabled&&g_cpu_access(q->hw,1)!=G_OK))return poison(v);if(v->ops.rebuild(v->ops.ctx,v->a.owner)!=G_OK||p_rebuilt(q)!=G_OK)return poison(v);return G_OK;}
int v_work(struct v_sched *v,g_u32 now,g_u32 budget){struct p_queue *q;int rc;if(!v)return G_BAD;if(v->state==V_FAILED)return G_FAULT;q=v->a.q;if(q->state==G_DEAD)return poison(v);if(v->a.direct||q->leased)return G_BUSY;if(!budget)return (q->count||q->state!=G_READY||v->state==V_DRAINING)?G_PENDING:G_OK;
 if(q->state==G_NEEDS_REDRAW){if(recover(v)!=G_OK)return G_FAULT;/* Old fences remain invalid; no queued command replay. */return G_REDRAW;}
 if(q->count){rc=p_pump(q,now,budget);if(rc==G_REDRAW)return G_REDRAW;if(rc!=G_OK&&rc!=G_PENDING)return poison(v);/* Switch on a separate work invocation. */return q->count||v->state==V_DRAINING?G_PENDING:G_OK;}
 if(v->state==V_RUNNING)return G_OK;
 if(v->ops.hide(v->ops.ctx)!=G_OK||q->cursor_visible)return poison(v);
 if(p_begin_direct(q)!=G_OK)return poison(v);
 /* The platform must preserve/restore both pages if double buffering is on.
  * Failure may have partially changed VRAM: never silently resume old owner. */
 if(v->ops.save(v->ops.ctx,v->a.owner)!=G_OK||v->ops.restore(v->ops.ctx,v->target)!=G_OK){p_end_direct(q);return poison(v);}
 if(p_end_direct(q)!=G_OK||a_release(&v->a,v->a.owner,v->gen)!=G_OK||a_claim(&v->a,v->target,&v->gen)!=G_OK)return poison(v);
 v->target=0;v->state=V_RUNNING;return G_OK;}
void v_irq_notify(void (*wake)(void *),void *ctx){if(wake)wake(ctx);}
