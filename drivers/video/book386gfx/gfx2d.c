#include "gfx2d.h"
#define MIN(a,b) ((a)<(b)?(a):(b))
static int surface_ok(struct g_surface s){return s.bpp>=1&&s.bpp<=4&&s.width&&s.height&&s.pitch&&s.base<s.limit&&s.width<=s.pitch/s.bpp&&s.height<=(s.limit-s.base)/s.pitch;}
static int rect_ok(struct g_surface s,struct g_rect r){return surface_ok(s)&&r.w&&r.h&&r.x<s.width&&r.y<s.height&&r.w<=s.width-r.x&&r.h<=s.height-r.y;}
static int wr(struct g_engine *e,g_u32 r,g_u8 v){return e->io.wr(e->io.ctx,r,v);}
static int rd(struct g_engine *e,g_u32 r,g_u8 *v){return e->io.rd(e->io.ctx,r,v);}
static int wn(struct g_engine *e,g_u32 r,g_u32 v,g_u32 n){g_u32 i;for(i=0;i<n;i++)if(wr(e,r+i,(g_u8)(v>>(8*i))))return -1;return 0;}
/* A fault may have modified source pixels; never replay. Reset sequence is provisional. */
static int recover(struct g_engine *e){g_u8 status;if(wr(e,0x31,4)||wr(e,0x31,0)||rd(e,0x31,&status)||(status&1)){e->state=G_DEAD;return G_FAULT;}e->state=G_NEEDS_REDRAW;return G_REDRAW;}
int g_init(struct g_engine *e,struct g_io io,struct g_surface s,g_u32 timeout){if(!e||!io.rd||!io.wr||!surface_ok(s)||s.limit>0x200000u||s.pitch>4095||!timeout||timeout>=0x80000000u)return G_BAD;e->io=io;e->s=s;e->state=G_READY;e->timeout=timeout;e->rop_mask=1u<<12;e->rop_codes[12]=0x0d;return G_OK;}
/* Split only vertically unless horizontal tiling is required; in that case use one row
 * per band. This preserves byte ordering even for arbitrary 2D overlap. */
static int launch(struct g_engine *e,g_u32 now){g_u32 w=MIN(e->remaining_x,e->cols),h=MIN(e->remaining_y,e->band),x=e->reverse?e->remaining_x-w:e->w-e->remaining_x,y=e->reverse?e->remaining_y-h:e->h-e->remaining_y,sp=e->sp,dp=e->dp,s=e->src+y*sp+x*e->s.bpp,d=e->dst+y*dp+x*e->s.bpp,n=w*e->s.bpp;g_u8 status;
 if(rd(e,0x31,&status))return recover(e);
 if(status&1)return recover(e);
 if(e->reverse){s+=(h-1)*sp+n-1;d+=(h-1)*dp+n-1;}
 /* GD542x register assumptions: indexed PIO, width in bytes minus one, height minus one. */
 if(wn(e,0x20,n-1,2)||wn(e,0x22,h-1,2)||wn(e,0x24,dp,2)||wn(e,0x26,sp,2)||wn(e,0x28,d,3)||wn(e,0x2c,s,3)||wr(e,0x2f,0)||wr(e,0x30,(g_u8)e->reverse)||wr(e,0x32,e->active_rop)||wr(e,0x31,2))return recover(e);
 e->remaining_x-=w;if(!e->remaining_x){e->remaining_x=e->w;e->remaining_y-=h;}e->deadline=now+e->timeout;return G_PENDING;}
/* Different pitches are safe for disjoint allocations. Ambiguous aliases
 * with different pitches are rejected before touching any register. */
static int copy_rop(struct g_engine *e,struct g_surface src,struct g_surface dst,struct g_rect r,g_u32 dx,g_u32 dy,g_u32 truth,g_u32 now){struct g_rect d={dx,dy,r.w,r.h};g_u8 status;g_u32 a,b;if(!e)return G_BAD;if(e->state==G_ACTIVE)return G_BUSY;if(e->state==G_DEAD)return G_FAULT;if(e->state==G_NEEDS_REDRAW)return G_REDRAW;if(truth>15||!(e->rop_mask&(1u<<truth)))return G_UNSUPPORTED;if(!rect_ok(src,r)||!rect_ok(dst,d)||src.pitch>4095||dst.pitch>4095||src.bpp!=e->s.bpp||dst.bpp!=e->s.bpp||src.limit!=e->s.limit||dst.limit!=e->s.limit)return G_BAD;if(src.pitch!=dst.pitch&&src.base<dst.base+dst.height*dst.pitch&&dst.base<src.base+src.height*src.pitch)return G_UNSUPPORTED;a=src.base+r.y*src.pitch+r.x*src.bpp;b=dst.base+dy*dst.pitch+dx*dst.bpp;if(rd(e,0x31,&status))return recover(e);if(status&1)return G_BUSY;if(a==b&&truth==12)return G_OK;e->active_rop=e->rop_codes[truth];e->src=a;e->dst=b;e->sp=src.pitch;e->dp=dst.pitch;e->reverse=src.pitch==dst.pitch&&b>a;e->w=e->remaining_x=r.w;e->h=e->remaining_y=r.h;e->cols=2048/e->s.bpp;e->band=r.w>e->cols?1:1024;e->state=G_ACTIVE;return launch(e,now);}
/* Trusted hardware profile supplies a verified truth-table encoding. */
int g_rop_config(struct g_engine *e,g_u32 mask,const g_u8 codes[16]){g_u32 i,j;if(!e||!codes||mask&~0xffffu||!(mask&(1u<<12))||codes[12]!=0x0d)return G_BAD;if(e->state!=G_READY)return G_BUSY;for(i=0;i<16;i++)if(mask&(1u<<i))for(j=0;j<i;j++)if((mask&(1u<<j))&&codes[i]==codes[j])return G_BAD;for(i=0;i<16;i++)if(mask&(1u<<i))e->rop_codes[i]=codes[i];e->rop_mask=mask;return G_OK;}
int g_copy_between(struct g_engine *e,struct g_surface src,struct g_surface dst,struct g_rect r,g_u32 dx,g_u32 dy,g_u32 now){return copy_rop(e,src,dst,r,dx,dy,12,now);}
int g_rop_copy(struct g_engine *e,struct g_rect r,g_u32 dx,g_u32 dy,g_u32 truth,g_u32 now){if(!e)return G_BAD;return copy_rop(e,e->s,e->s,r,dx,dy,truth,now);}
int g_copy(struct g_engine *e,struct g_rect r,g_u32 dx,g_u32 dy,g_u32 now){if(!e)return G_BAD;return g_copy_between(e,e->s,e->s,r,dx,dy,now);}
int g_poll(struct g_engine *e,g_u32 now){g_u8 status;if(e->state==G_DEAD)return G_FAULT;if(e->state==G_NEEDS_REDRAW)return G_REDRAW;if(e->state==G_READY)return G_OK;if(rd(e,0x31,&status))return recover(e);if(status&1){if((g_u32)(now-e->deadline)<0x80000000u)return recover(e);return G_PENDING;}if(!e->remaining_y){e->state=G_READY;return G_OK;}return launch(e,now);}
int g_redrawn(struct g_engine *e){if(e->state==G_DEAD)return G_FAULT;if(e->state==G_ACTIVE)return G_BUSY;if(e->state!=G_NEEDS_REDRAW)return G_BAD;e->state=G_READY;return G_OK;}
static int bank_ok(struct g_bank *b,g_u32 off,g_u32 len){g_u32 last,bank;if(!b||!b->select||!b->read||!b->write||!b->gran||b->gran>b->window||off>b->size||len>b->size-off)return 0;if(!len)return 1;last=off+len-1;bank=MIN(last/b->gran,b->maxbank);return last-bank*b->gran<b->window;}
int g_transfer(struct g_bank *b,g_u32 off,g_u8 *buf,g_u32 len,int write){g_u32 bank,base,delta,n;if(!bank_ok(b,off,len)||(!buf&&len))return G_BAD;if(!len)return G_OK;while(len){bank=MIN(off/b->gran,b->maxbank);base=bank*b->gran;delta=off-base;n=MIN(len,b->window-delta);if(b->select(b->ctx,bank)||(write?b->write(b->ctx,delta,buf,n):b->read(b->ctx,delta,buf,n)))return G_FAULT;off+=n;buf+=n;len-=n;}return G_OK;}
g_u32 g_rop(g_u32 s,g_u32 d,g_u32 t){g_u32 r=0;if(t&1)r|=~s&~d;if(t&2)r|=~s&d;if(t&4)r|=s&~d;if(t&8)r|=s&d;return r;}
int g_swrect(struct g_bank *b,struct g_surface s,struct g_rect r,g_u32 c,g_u32 truth){g_u8 buf[128],pattern[4];g_u32 y,x,n,k,off,j,bytes,i,start,span;int rc,direct=truth==12||truth==3||truth==0||truth==15;if(!b||!rect_ok(s,r)||s.limit>b->size||truth>15)return G_BAD;start=s.base+r.y*s.pitch+r.x*s.bpp;span=(r.h-1)*s.pitch+r.w*s.bpp;if(!bank_ok(b,start,span))return G_BAD;/* initialize reusable scanline chunk once for destination-independent ROPs */if(direct){for(j=0;j<s.bpp;j++)pattern[j]=(g_u8)g_rop(c>>(8*j),0,truth);for(k=0;k<sizeof buf/s.bpp;k++)for(j=0;j<s.bpp;j++)buf[k*s.bpp+j]=pattern[j];}for(y=0;y<r.h;y++){for(x=0;x<r.w;x+=n){n=MIN(r.w-x,(g_u32)sizeof buf/s.bpp);bytes=n*s.bpp;off=s.base+(r.y+y)*s.pitch+(r.x+x)*s.bpp;if(!direct){rc=g_transfer(b,off,buf,bytes,0);if(rc)return rc;for(k=0;k<n;k++)for(j=0;j<s.bpp;j++){i=k*s.bpp+j;buf[i]=(g_u8)g_rop(c>>(8*j),buf[i],truth);}}rc=g_transfer(b,off,buf,bytes,1);if(rc)return rc;}}return G_OK;}
/* Signed destination clipping, avoids INT_MIN negation and signed addition. */
int g_clip(int x,int y,g_u32 w,g_u32 h,g_u32 sw,g_u32 sh,struct g_rect *r,g_u32 *sx,g_u32 *sy){g_u32 dx=x<0?0:(g_u32)x,dy=y<0?0:(g_u32)y,a=x<0?0u-(g_u32)x:0,b=y<0?0u-(g_u32)y:0;if(!r||!sx||!sy||a>=w||b>=h||dx>=sw||dy>=sh)return 0;r->x=dx;r->y=dy;r->w=MIN(w-a,sw-dx);r->h=MIN(h-b,sh-dy);*sx=a;*sy=b;return 1;}
/* Guard direct access against an active or failed graphics engine. REDRAW grants
 * access only to an explicit reconstruction operation after confirmed reset. */
int g_cpu_access(const struct g_engine *e,int rebuild){if(e->state==G_READY)return G_OK;if(e->state==G_NEEDS_REDRAW)return rebuild?G_OK:G_REDRAW;return e->state==G_ACTIVE?G_BUSY:G_FAULT;}
