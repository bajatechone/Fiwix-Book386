#include "cursor.h"
static int idle(struct p_queue *q){if(q->state==G_DEAD)return G_FAULT;if(q->state!=G_READY)return G_REDRAW;if(q->count||q->leased)return G_BUSY;if(q->hw_enabled)return g_cpu_access(q->hw,0);return G_OK;}
static int dead(struct p_cursor *c){c->valid=0;c->q->cursor_dirty=1;c->q->state=G_DEAD;c->q->bank.valid=0;if(c->q->hw_enabled)c->q->hw->state=G_DEAD;return G_FAULT;}
int p_cursor_init(struct p_cursor *c,struct p_queue *q,g_u32 base,g_u32 size,g_u32 align,void *ctx,int (*apply)(void *,g_u32,g_u32,g_u32,g_u32,int)){g_u32 bytes;int rc;if(!c||!q||!apply||!align||(size!=32&&size!=64)||base%align||q->cursor_bytes)return G_BAD;if((rc=idle(q)))return rc;bytes=size*size/4;if(!p_region_ok(q,base,bytes))return G_BAD;c->q=q;c->base=base;c->size=size;c->bytes=bytes;c->ctx=ctx;c->apply=apply;c->valid=0;q->cursor_base=base;q->cursor_bytes=bytes;q->cursor_dirty=1;/* Initial hide establishes ownership of the sprite. */if(apply(ctx,base,size,0,0,0)!=G_OK)return dead(c);q->cursor_visible=0;return G_OK;}
int p_cursor_hide(struct p_cursor *c){int rc;if(!c||!c->q||!c->apply)return G_BAD;if((rc=idle(c->q)))return rc;if(c->q->cursor_visible&&c->apply(c->ctx,c->base,c->size,0,0,0)!=G_OK)return dead(c);c->q->cursor_visible=0;return G_OK;}
/* Avoid signed overflow by restricting the public position to signed 16-bit,
 * then subtracting the small hotspot. Fully clipped cursor is hidden. */
int p_cursor_update(struct p_cursor *c,int x,int y,g_u32 hx,g_u32 hy,const g_u8 *src,g_u32 len){g_u8 tmp[P_CURSOR_MAX];struct g_rect r;g_u32 sx,sy,plane,stride,i,j,k,o;int rc,changed;if(!c||!c->q||!src||len!=c->bytes||hx>=c->size||hy>=c->size||x<-32768||x>32767||y<-32768||y>32767)return G_BAD;if((rc=idle(c->q)))return rc;if(!g_clip(x-(int)hx,y-(int)hy,c->size,c->size,c->q->s.width,c->q->s.height,&r,&sx,&sy))return p_cursor_hide(c);plane=c->bytes/2;stride=c->size/8;
/* Interior fast path: exact canonical image, no clipping work. */
if(!sx&&!sy&&r.w==c->size&&r.h==c->size){for(i=0;i<c->bytes;i++)tmp[i]=src[i];}else{for(i=0;i<plane;i++){tmp[i]=255;tmp[plane+i]=0;}for(j=0;j<r.h;j++)for(i=0;i<r.w;i++){k=(j+sy)*stride+(i+sx)/8;o=j*stride+i/8;g_u8 mask=(g_u8)(0x80u>>(i%8)),sm=(g_u8)(0x80u>>((i+sx)%8));if(!(src[k]&sm))tmp[o]&=(g_u8)~mask;if(src[plane+k]&sm)tmp[plane+o]|=mask;}}
changed=!c->valid||c->q->cursor_dirty;for(i=0;!changed&&i<c->bytes;i++)if(c->resident[i]!=tmp[i])changed=1;
if(changed){if((rc=p_cursor_hide(c)))return rc;if(p_xfer(&c->q->bank,c->base,tmp,c->bytes,1)!=G_OK)return dead(c);for(i=0;i<c->bytes;i++)c->resident[i]=tmp[i];c->valid=1;c->q->cursor_dirty=0;}
if(c->apply(c->ctx,c->base,c->size,r.x,r.y,1)!=G_OK)return dead(c);
c->q->cursor_visible=1;return G_OK;}
