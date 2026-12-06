#include "fiwix_adapter.h"
#include "console_plan.h"
static int failed(struct k_video *k){struct p_queue *q=k->v.a.q;k->mode=K_FAILED;k->v.state=V_FAILED;q->state=G_DEAD;q->bank.valid=0;q->cursor_dirty=1;p_damage_full(q);if(q->hw_enabled)q->hw->state=G_DEAD;return G_FAULT;}
static int mode(struct k_video *k,int want){if(!k||!k->v.a.q)return G_BAD;if(k->mode==K_FAILED)return G_FAULT;if(k->mode==K_STOPPED)return G_UNSUPPORTED;return k->mode==want?G_OK:G_BUSY;}
static int owner(struct k_video *k,g_u32 o,g_u32 g){return o&&g&&o==k->v.a.owner&&g==k->v.gen;}
int k_init(struct k_video *k,struct p_queue *q,struct v_ops ops,g_u32 o){int rc;if(!k)return G_BAD;rc=v_init(&k->v,q,ops,o);if(rc)return rc;k->mode=K_CONSOLE;k->c.q=0;k->pages.active=0;k->rebuild_console=0;return G_OK;}
int k_batch(struct k_video *k,g_u32 o,g_u32 g,const struct a_cmd *a,g_u32 n,struct a_fence *f){int rc=mode(k,K_CONSOLE);return rc?rc:v_batch(&k->v,o,g,a,n,f);}
int k_scroll(struct k_video *k,g_u32 o,g_u32 g,g_u32 cols,g_u32 cw,g_u32 ch,g_u32 top,g_u32 bottom,g_u32 rows,int down,g_u32 bg,struct a_fence *f){struct a_cmd a[2];g_u32 n;int rc=mode(k,K_CONSOLE);if(rc)return rc;if(!owner(k,o,g)||!f)return G_BAD;if(k->v.state!=V_RUNNING)return G_BUSY;rc=c_scroll_plan(k->v.a.q->s,cols,cw,ch,top,bottom,rows,down,bg,a,&n);if(rc)return rc;if(!n)return G_BAD;return k_batch(k,o,g,a,n,f);}
int k_switch(struct k_video *k,g_u32 o){int rc=mode(k,K_CONSOLE);return rc?rc:v_switch(&k->v,o);}
int k_work(struct k_video *k,g_u32 now,g_u32 budget){int rc;if(!k||!k->v.a.q)return G_BAD;if(k->mode==K_FAILED)return G_FAULT;if(k->mode==K_STOPPED)return G_UNSUPPORTED;if(k->mode==K_CONSOLE){rc=v_work(&k->v,now,budget);if(rc==G_FAULT)return failed(k);return rc;}if(k->mode==K_LEAVING)return G_PENDING;if(k->v.a.q->state!=G_READY)return failed(k);/* Queue state is READY while compositor holds a private lease. */if(!k->c.active)return G_OK;rc=c_pump(&k->c,now,budget);return rc==G_PENDING||rc==G_OK?rc:failed(k);}
int k_enter_desktop_ex(struct k_video *k,g_u32 o,g_u32 g,g_u32 base,g_u32 bytes,g_u32 bg,g_u32 threshold,int reconstruct,g_u32 back,g_u32 align,void *ctx,int (*latch)(void *,g_u32)){
 struct p_queue *q;int rc=mode(k,K_CONSOLE);g_u32 size;if(rc)return rc;if(!owner(k,o,g)||(reconstruct!=0&&reconstruct!=1))return G_BAD;q=k->v.a.q;
 if(k->v.state!=V_RUNNING||k->v.a.direct||q->leased||q->count)return G_BUSY;
 if(q->state!=G_READY)return q->state==G_DEAD?failed(k):G_REDRAW;
 if(q->page_active||k->v.a.generation==~0u)return G_UNSUPPORTED;
 if(!p_region_ok(q,base,bytes)||bytes<q->s.bpp)return G_BAD;
 if(latch){size=q->s.pitch*q->s.height;if(!align||back%align||q->s.base%align||!p_region_ok(q,back,size)||(base<back+size&&back<base+bytes))return G_BAD;}
 if(k->v.ops.hide(k->v.ops.ctx)!=G_OK||q->cursor_visible)return failed(k);
 if(!reconstruct){if(p_begin_direct(q)!=G_OK)return failed(k);rc=k->v.ops.save(k->v.ops.ctx,o);if(p_end_direct(q)!=G_OK||rc!=G_OK)return failed(k);}
 k->original=q->s.base;k->rebuild_console=reconstruct;k->pages.active=0;
 if(latch){rc=p_pages_init(&k->pages,q,back,align,ctx,latch);if(rc)return rc;}
 rc=c_init(&k->c,q,base,bytes,bg,threshold);if(rc)return failed(k);k->mode=K_DESKTOP;return G_OK;}
int k_enter_desktop(struct k_video *k,g_u32 o,g_u32 g,g_u32 base,g_u32 bytes,g_u32 bg,g_u32 threshold){return k_enter_desktop_ex(k,o,g,base,bytes,bg,threshold,0,0,0,0,0);}
int k_present(struct k_video *k,g_u32 o,g_u32 g){int rc=mode(k,K_DESKTOP);if(rc)return rc;if(!owner(k,o,g)||!k->pages.active)return G_BAD;rc=c_present(&k->c,&k->pages);return rc==G_FAULT||rc==G_REDRAW?failed(k):rc;}
int k_leave_desktop(struct k_video *k,g_u32 o,g_u32 g){struct p_queue *q;int rc;if(!k||!k->v.a.q)return G_BAD;if(k->mode!=K_LEAVING){rc=mode(k,K_DESKTOP);if(rc)return rc;}if(!owner(k,o,g))return G_BAD;q=k->v.a.q;if(q->state!=G_READY)return failed(k);if(q->leased||q->count)return G_BUSY;
 if(k->mode==K_DESKTOP){if(k->c.active)return G_BUSY;if(k->v.ops.hide(k->v.ops.ctx)!=G_OK||q->cursor_visible)return failed(k);if(c_close(&k->c)!=G_OK)return failed(k);k->mode=K_LEAVING;}
 if(k->pages.active){rc=p_pages_close(&k->pages,k->original);if(rc==G_PENDING)return rc;if(rc!=G_OK)return failed(k);}
 if(p_begin_direct(q)!=G_OK)return failed(k);
 rc=k->rebuild_console?k->v.ops.rebuild(k->v.ops.ctx,o):k->v.ops.restore(k->v.ops.ctx,o);if(p_end_direct(q)!=G_OK||rc!=G_OK)return failed(k);
 if(a_release(&k->v.a,o,g)!=G_OK||a_claim(&k->v.a,o,&k->v.gen)!=G_OK)return failed(k);
 k->mode=K_CONSOLE;return G_OK;}
int k_shutdown(struct k_video *k,g_u32 o,g_u32 g){int rc=mode(k,K_CONSOLE);struct p_queue *q;if(rc)return rc;if(!owner(k,o,g))return G_BAD;q=k->v.a.q;if(k->v.state!=V_RUNNING||k->v.a.direct||q->leased||q->count||q->page_active)return G_BUSY;if(q->state!=G_READY)return failed(k);if(k->v.ops.hide(k->v.ops.ctx)!=G_OK||q->cursor_visible)return failed(k);if(q->hw_enabled&&g_cpu_access(q->hw,0)!=G_OK)return failed(k);if(a_release(&k->v.a,o,g)!=G_OK)return failed(k);k->mode=K_STOPPED;return G_OK;}
