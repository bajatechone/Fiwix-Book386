#include "compositor.h"
#define MIN(a,b) ((a)<(b)?(a):(b))
static int idle(struct c_comp *c){if(!c||!c->q)return G_BAD;if(c->q->state==G_DEAD)return G_FAULT;if(c->q->state==G_NEEDS_REDRAW)return G_REDRAW;if(c->active||c->q->count||c->q->leased)return G_BUSY;return G_OK;}
/* Trusted compositor lease: accesses only the reserved pool and target.
 * Unlike raw framebuffer leases, does not invalidate unrelated VRAM caches.
 * Caller serializes against all other device owners. */
static int comp_lease(struct c_comp *c,int drawing){struct p_queue *p=c->q;int rc=idle(c);if(rc)return rc;if(p->cursor_visible)return G_BUSY;if(p->hw_enabled&&(rc=g_cpu_access(p->hw,0)))return rc;p->leased=1;p->bank.valid=0;if(drawing)p_damage_full(p);return G_OK;}
static int valid(struct c_comp *c,g_u32 id){return id<C_WINDOWS&&c->win[id].used;}
static int bounds(struct c_comp *c,struct c_window *w,struct g_rect *r,g_u32 *sx,g_u32 *sy){return w->visible&&g_clip(w->x,w->y,w->s.width,w->s.height,c->target.width,c->target.height,r,sx,sy);}
static void damage_add(struct c_comp *c,struct g_rect r){d_add(&c->damage,r);if(c->double_buffer)d_add(&c->other_damage,r);}
void c_invalidate(struct c_comp *c){if(c){d_full(&c->damage);if(c->double_buffer)d_full(&c->other_damage);}}
static void mark(struct c_comp *c,struct c_window *w){struct g_rect r;g_u32 sx,sy;if(bounds(c,w,&r,&sx,&sy))damage_add(c,r);}
static int fault(struct c_comp *c,int rc){struct p_queue *p=c->q;g_u32 i;for(i=0;i<p->cache_count;i++)p->cache[i].valid=0;p->cache_slot=P_CACHE_MAX;p->cache_row=p->cache_next=0;p->cursor_dirty=1;c->active=c->flight=0;p->bank.valid=0;p->leased=0;p->state=rc==G_REDRAW?G_NEEDS_REDRAW:G_DEAD;c_invalidate(c);p_damage_full(p);return rc==G_REDRAW?G_REDRAW:G_FAULT;}
int c_init(struct c_comp *c,struct p_queue *p,g_u32 base,g_u32 bytes,g_u32 bg,g_u32 threshold){g_u32 i;if(!c||!p||p->state!=G_READY||p->count||p->leased||p->comp_bytes||!p_region_ok(p,base,bytes)||bytes<p->s.bpp)return G_BAD;c->q=p;c->target=p->s;c->base=base;c->bytes=bytes;c->bg=bg;c->threshold=threshold;c->count=0;c->active=c->flight=0;c->cursor_on=0;c->double_buffer=p->page_active;for(i=0;i<C_WINDOWS;i++)c->win[i].used=0;p->comp_base=base;p->comp_bytes=bytes;d_init(&c->damage,p->s.width,p->s.height);d_init(&c->other_damage,p->s.width,p->s.height);c_invalidate(c);return G_OK;}
int c_close(struct c_comp *c){int rc=idle(c);if(rc)return rc;c->q->comp_bytes=0;c->q->comp_base=0;c->q=0;return G_OK;}
/* First-fit over packed surface allocations. Existing surfaces stay pinned. */
static int gap(struct c_comp *c,g_u32 n,g_u32 *out){g_u32 base=c->base,end=base+c->bytes,j,next;for(;;){if(n>end-base)return G_BUSY;next=base;for(j=0;j<C_WINDOWS;j++)if(c->win[j].used){struct g_surface s=c->win[j].s;g_u32 e=s.base+s.height*s.pitch;if(base<e&&s.base<base+n&&e>next)next=e;}if(next==base){*out=base;return G_OK;}base=next;}}
static int geometry(struct c_comp *c,g_u32 w,g_u32 h,g_u32 *pitch,g_u32 *n){if(!w||!h||w>c->target.width)return G_BAD;*pitch=w*c->target.bpp;if(h>c->bytes/ *pitch)return G_BAD;*n=h* *pitch;return G_OK;}
static g_u32 free_bytes(struct c_comp *c){g_u32 i,n=c->bytes;for(i=0;i<C_WINDOWS;i++)if(c->win[i].used)n-=c->win[i].s.height*c->win[i].s.pitch;return n;}
int c_create(struct c_comp *c,g_u32 w,g_u32 h,g_u32 *id){g_u32 i,base,n,pitch;int rc=idle(c);struct c_window *v;if(rc)return rc;if(!id||geometry(c,w,h,&pitch,&n))return G_BAD;for(i=0;i<C_WINDOWS&&c->win[i].used;i++);if(i==C_WINDOWS)return G_BUSY;rc=gap(c,n,&base);if(rc)return rc;v=&c->win[i];v->s=c->target;v->s.base=base;v->s.width=w;v->s.height=h;v->s.pitch=pitch;v->visible=0;v->keyed=0;v->key=0;v->x=v->y=0;
rc=comp_lease(c,0);if(rc)return rc;rc=g_swrect(&c->q->bank.io,v->s,(struct g_rect){0,0,w,h},0,12);if(rc)return fault(c,rc);p_end_direct(c->q);v->used=1;c->z[c->count++]=i;*id=i;return G_OK;}
/* G_PENDING means compact and retry create after pumping; no output pointer retained. */
int c_create_auto(struct c_comp *c,g_u32 w,g_u32 h,g_u32 *id){g_u32 pitch,n,base;int rc=idle(c);if(rc)return rc;if(!id||geometry(c,w,h,&pitch,&n))return G_BAD;if(c->count==C_WINDOWS||free_bytes(c)<n)return G_BUSY;rc=gap(c,n,&base);if(rc==G_BUSY)return c_compact(c);if(rc)return rc;return c_create(c,w,h,id);}
int c_remove(struct c_comp *c,g_u32 id){g_u32 i;int rc=idle(c);if(rc)return rc;if(!valid(c,id))return G_BAD;mark(c,&c->win[id]);for(i=0;c->z[i]!=id;i++);for(;i+1<c->count;i++)c->z[i]=c->z[i+1];c->count--;c->win[id].used=0;return G_OK;}
int c_place(struct c_comp *c,g_u32 id,int x,int y,int visible){struct c_window *w;int rc=idle(c);if(rc)return rc;if(!valid(c,id)||(visible!=0&&visible!=1))return G_BAD;w=&c->win[id];mark(c,w);w->x=x;w->y=y;w->visible=visible;mark(c,w);return G_OK;}
int c_key(struct c_comp *c,g_u32 id,int enabled,g_u32 key){int rc=idle(c);if(rc)return rc;if(!valid(c,id)||(enabled!=0&&enabled!=1))return G_BAD;mark(c,&c->win[id]);c->win[id].keyed=enabled;c->win[id].key=key;return G_OK;}
static int cursor_bounds(struct c_comp *c,struct g_rect *r){g_u32 sx,sy;return c->cursor_on&&g_clip(c->cursor_x,c->cursor_y,16,16,c->target.width,c->target.height,r,&sx,&sy);}
int c_soft_cursor(struct c_comp *c,int x,int y,int visible,const g_u8 *bits){struct g_rect r;g_u32 i;int rc=idle(c);if(rc)return rc;if((visible!=0&&visible!=1)||(visible&&!bits))return G_BAD;if(cursor_bounds(c,&r))damage_add(c,r);c->cursor_x=x;c->cursor_y=y;c->cursor_on=visible;if(visible)for(i=0;i<64;i++)c->cursor_bits[i]=bits[i];if(cursor_bounds(c,&r))damage_add(c,r);return G_OK;}
int c_raise(struct c_comp *c,g_u32 id){g_u32 i;int rc=idle(c);if(rc)return rc;if(!valid(c,id))return G_BAD;for(i=0;c->z[i]!=id;i++);for(;i+1<c->count;i++)c->z[i]=c->z[i+1];c->z[i]=id;mark(c,&c->win[id]);return G_OK;}
int c_upload(struct c_comp *c,g_u32 id,struct g_rect r,const g_u8 *src,g_u32 pitch,g_u32 bytes){struct c_window *w;g_u32 y,n;int rc=idle(c);if(rc)return rc;if(!valid(c,id)||!src)return G_BAD;w=&c->win[id];if(!r.w||!r.h||r.x>=w->s.width||r.y>=w->s.height||r.w>w->s.width-r.x||r.h>w->s.height-r.y)return G_BAD;n=r.w*w->s.bpp;if(pitch<n||bytes<n||r.h-1>(bytes-n)/pitch)return G_BAD;rc=comp_lease(c,0);if(rc)return rc;for(y=0;y<r.h;y++){rc=p_xfer(&c->q->bank,w->s.base+(r.y+y)*w->s.pitch+r.x*w->s.bpp,(g_u8 *)(src+y*pitch),n,1);if(rc)return fault(c,rc);}p_end_direct(c->q);{struct g_rect v;g_u32 sx,sy,l,t,rr,bb;if(bounds(c,w,&v,&sx,&sy)){l=r.x>sx?r.x:sx;t=r.y>sy?r.y:sy;rr=MIN(r.x+r.w,sx+v.w);bb=MIN(r.y+r.h,sy+v.h);if(l<rr&&t<bb)damage_add(c,(struct g_rect){v.x+l-sx,v.y+t-sy,rr-l,bb-t});}}return G_OK;}
static int same_target(struct g_surface a,struct g_surface b){return a.base==b.base&&a.width==b.width&&a.height==b.height&&a.bpp==b.bpp&&a.pitch==b.pitch&&a.limit==b.limit;}
int c_begin(struct c_comp *c){int rc=idle(c);if(rc)return rc;if(!same_target(c->target,c->q->s))return G_UNSUPPORTED;if(!c->damage.count)return G_OK;rc=comp_lease(c,1);if(rc)return rc;c->active=1;c->flight=0;c->region=0;c->x=c->damage.rect[0].x;c->y=c->damage.rect[0].y;c->run=0;return G_PENDING;}
/* Partition damage into bands at window edges. Only the highest visible owner
 * of each horizontal span is read; never composite obscured pixels. */
/* Each span is inside or outside every visible window. Opaque windows hide
 * lower keyed layers; the software path is needed only for keys above the
 * highest opaque window, or for the software cursor. */
static void plan(struct c_comp *c){struct g_rect d=c->damage.rect[c->region],r;g_u32 i,sx,sy,ex=d.x+d.w,ey=d.y+d.h;int owner=-1,overlay=0;c->cursor_span=0;for(i=0;i<c->count;i++){struct c_window *w=&c->win[c->z[i]];if(!bounds(c,w,&r,&sx,&sy))continue;if(r.y>c->y)ey=MIN(ey,r.y);else if(r.y+r.h>c->y){ey=MIN(ey,r.y+r.h);if(r.x>c->x)ex=MIN(ex,r.x);else if(r.x+r.w>c->x){ex=MIN(ex,r.x+r.w);if(w->keyed)overlay=1;else{owner=(int)c->z[i];overlay=0;}}}}if(cursor_bounds(c,&r)){if(r.y>c->y)ey=MIN(ey,r.y);else if(r.y+r.h>c->y){ey=MIN(ey,r.y+r.h);if(r.x>c->x)ex=MIN(ex,r.x);else if(r.x+r.w>c->x){ex=MIN(ex,r.x+r.w);c->cursor_span=1;}}}c->band=ey-c->y;c->run=ex-c->x;c->row=0;c->upload_pos=0;c->owner=owner;c->overlay=overlay;}
/* Resolve keyed layers front-to-back. Never read a lower source pixel
 * already covered by a higher opaque pixel. Reads may be split into runs. */
static int overlay_chunk(struct c_comp *c,g_u32 off,g_u8 *buf,g_u32 n){
 g_u8 src[128],covered[128];g_u32 i,j,k,bpp=c->target.bpp,sx,sy,pixels=n/bpp,left=pixels,a,z;struct g_rect r;int rc;
 for(j=0;j<pixels;j++)covered[j]=0;
 for(i=c->count;c->overlay&&i&&left;i--){struct c_window *w=&c->win[c->z[i-1]];
  if(!bounds(c,w,&r,&sx,&sy)||c->x<r.x||c->x>=r.x+r.w||c->y<r.y||c->y>=r.y+r.h)continue;
  sx=c->x-(g_u32)w->x;sy=c->y-(g_u32)w->y;
  for(a=0;a<pixels;a=z){while(a<pixels&&covered[a])a++;z=a;while(z<pixels&&!covered[z])z++;if(a==z)break;
   rc=p_xfer(&c->q->bank,w->s.base+(sy+c->row)*w->s.pitch+sx*bpp+off+a*bpp,src,(z-a)*bpp,0);if(rc)return rc;
   for(j=a;j<z;j++){g_u32 q=(j-a)*bpp;for(k=0;w->keyed&&k<bpp&&src[q+k]==(g_u8)(w->key>>(8*k));k++);if(!w->keyed||k!=bpp){for(k=0;k<bpp;k++)buf[j*bpp+k]=src[q+k];covered[j]=1;left--;}}
  }
  if(!w->keyed)break;
 }
 if(c->overlay&&left)for(j=0;j<pixels;j++)if(!covered[j])for(k=0;k<bpp;k++)buf[j*bpp+k]=(g_u8)(c->bg>>(8*k));
 if(c->cursor_span){sy=c->y+c->row-(g_u32)c->cursor_y;sx=c->x+off/bpp-(g_u32)c->cursor_x;for(j=0;j<n;j+=bpp,sx++){g_u32 o=sy*2+sx/8;g_u8 mask=(g_u8)(0x80u>>(sx%8));g_u8 aa=c->cursor_bits[o]&mask?255:0,x=c->cursor_bits[32+o]&mask?255:0;for(k=0;k<bpp;k++)buf[j+k]=(buf[j+k]&aa)^x;}}return G_OK;
}
static void advance(struct c_comp *c){struct g_rect d=c->damage.rect[c->region];c->x+=c->run;c->run=0;if(c->x==d.x+d.w){c->x=d.x;c->y+=c->band;if(c->y==d.y+d.h&&++c->region<c->damage.count){c->x=c->damage.rect[c->region].x;c->y=c->damage.rect[c->region].y;}}}
/* Off-screen copies and compaction share the compositor's exclusive lease.
 * A partial failure can destroy the authoritative backing surface, so never
 * advertise ordinary display-only reconstruction after such a failure. */
static int move_fault(struct c_comp *c){return fault(c,G_FAULT);}
static int move_rect_ok(struct g_surface s,struct g_rect r){return r.w&&r.h&&r.x<s.width&&r.y<s.height&&r.w<=s.width-r.x&&r.h<=s.height-r.y;}
static void move_setup(struct c_comp *c,struct g_surface a,struct g_surface b,struct g_rect r,g_u32 dx,g_u32 dy){c->move_src=a;c->move_dst=b;c->move_rect=r;c->move_dx=dx;c->move_dy=dy;c->move_row=0;c->upload_pos=0;c->move_started=0;c->flight=0;}
/* Resize to a disjoint packed allocation. Old metadata remains authoritative
 * until copy and exposed-area initialization finish. No raw pointers retained. */
int c_resize(struct c_comp *c,g_u32 id,g_u32 w,g_u32 h,g_u32 color){struct g_surface a,b;g_u32 pitch,n,base;int rc=idle(c);if(rc)return rc;if(!valid(c,id)||geometry(c,w,h,&pitch,&n))return G_BAD;a=c->win[id].s;if(a.width==w&&a.height==h)return G_OK;rc=gap(c,n,&base);if(rc)return rc;rc=comp_lease(c,0);if(rc)return rc;b=a;b.base=base;b.width=w;b.height=h;b.pitch=pitch;move_setup(c,a,b,(struct g_rect){0,0,MIN(w,a.width),MIN(h,a.height)},0,0);c->move_id=id;c->move_fill.h=0;c->move_color=color;c->move_fill_row=0;c->active=6;return G_PENDING;}
/* Resize in the original allocation, extending only into adjacent free space.
 * Packed pitch changes require directional row repacking. No relocation is
 * exposed until completion. Unlike disjoint resize, faults can destroy old pixels. */
int c_resize_inplace(struct c_comp *c,g_u32 id,g_u32 w,g_u32 h,g_u32 color){
 struct g_surface a,b;g_u32 pitch,n,end,i;int rc=idle(c);if(rc)return rc;
 if(!valid(c,id)||geometry(c,w,h,&pitch,&n))return G_BAD;
 a=c->win[id].s;if(a.width==w&&a.height==h)return G_OK;
 end=c->base+c->bytes;if(n>end-a.base)return G_BUSY;
 for(i=0;i<C_WINDOWS;i++)if(i!=id&&c->win[i].used){struct g_surface v=c->win[i].s;
  if(a.base<v.base+v.pitch*v.height&&v.base<a.base+n)return G_BUSY;
 }
 rc=comp_lease(c,0);if(rc)return rc;
 b=a;b.width=w;b.height=h;b.pitch=pitch;
 move_setup(c,a,b,(struct g_rect){0,0,MIN(w,a.width),MIN(h,a.height)},0,0);
 c->move_id=id;c->move_color=color;c->move_fill_row=0;c->active=8;
 /* Identical pitch: the retained pixels are already at their final addresses. */
 if(a.pitch==b.pitch)c->move_row=c->move_rect.h;
 return G_PENDING;
}
int c_resize_best(struct c_comp *c,g_u32 id,g_u32 w,g_u32 h,g_u32 color){
 int rc=c_resize_inplace(c,id,w,h,color);return rc==G_BUSY?c_resize(c,id,w,h,color):rc;
}
int c_pixcopy(struct c_comp *c,g_u32 src,g_u32 dst,struct g_rect r,g_u32 dx,g_u32 dy){int rc=idle(c);struct g_surface a,b;if(rc)return rc;if(!valid(c,src)||!valid(c,dst))return G_BAD;a=c->win[src].s;b=c->win[dst].s;if(!move_rect_ok(a,r)||!move_rect_ok(b,(struct g_rect){dx,dy,r.w,r.h}))return G_BAD;if(src==dst&&dx==r.x&&dy==r.y)return G_OK;rc=comp_lease(c,0);if(rc)return rc;move_setup(c,a,b,r,dx,dy);c->move_id=dst;c->move_fill.h=0;c->active=2;return G_PENDING;}
int c_scroll(struct c_comp *c,g_u32 id,struct g_rect r,int dy,g_u32 color){int rc=idle(c);g_u32 n;struct g_surface s;struct g_rect a;if(rc)return rc;if(!valid(c,id)||!move_rect_ok(c->win[id].s,r))return G_BAD;if(!dy)return G_OK;n=dy<0?0u-(g_u32)dy:(g_u32)dy;n=MIN(n,r.h);s=c->win[id].s;rc=comp_lease(c,0);if(rc)return rc;a=r;a.h-=n;if(dy<0)a.y+=n;move_setup(c,s,s,a,r.x,dy>0?r.y+n:r.y);c->move_id=id;c->move_fill=(struct g_rect){r.x,dy>0?r.y:r.y+r.h-n,r.w,n};c->move_color=color;c->move_fill_row=0;c->active=2;return G_PENDING;}
int c_compact(struct c_comp *c){int rc=idle(c);if(rc)return rc;if(!c->count)return G_OK;rc=comp_lease(c,0);if(rc)return rc;c->move_mask=0;c->move_next=c->base;c->move_id=C_WINDOWS;c->move_fill.h=0;c->active=3;return G_PENDING;}
/* One software row, with memmove ordering within it. Compaction always moves
 * lower in memory; arbitrary same-surface rectangle copies may move backward. */
static int move_swrow(struct c_comp *c){struct g_surface a=c->move_src,b=c->move_dst;struct g_rect r=c->move_rect;g_u8 tmp[128];g_u32 sa=a.base+r.y*a.pitch+r.x*a.bpp,da=b.base+c->move_dy*b.pitch+c->move_dx*b.bpp,rev=da>sa&&a.pitch==b.pitch,y=rev?r.h-1-c->move_row:c->move_row,total=r.w*a.bpp,left=total-c->upload_pos,n=MIN(left,(g_u32)sizeof tmp),off=rev?left-n:c->upload_pos;int rc;sa+=y*a.pitch;da+=y*b.pitch;rc=p_xfer(&c->q->bank,sa+off,tmp,n,0);if(rc)return rc;rc=p_xfer(&c->q->bank,da+off,tmp,n,1);if(rc)return rc;c->upload_pos+=n;if(c->upload_pos<total)return G_PENDING;c->upload_pos=0;return G_OK;}
static void mark_part(struct c_comp *c,struct c_window *w,struct g_rect r){struct g_rect v;g_u32 sx,sy,l,t,rr,bb;if(bounds(c,w,&v,&sx,&sy)){l=r.x>sx?r.x:sx;t=r.y>sy?r.y:sy;rr=MIN(r.x+r.w,sx+v.w);bb=MIN(r.y+r.h,sy+v.h);if(l<rr&&t<bb)damage_add(c,(struct g_rect){v.x+l-sx,v.y+t-sy,rr-l,bb-t});}}
int c_upload_async(struct c_comp *c,g_u32 id,struct g_rect r,const g_u8 *src,g_u32 pitch,g_u32 bytes){g_u32 n,y,x;int rc=idle(c);if(rc)return rc;if(!valid(c,id)||!src||!move_rect_ok(c->win[id].s,r))return G_BAD;n=r.w*c->win[id].s.bpp;if(n>C_UPLOAD_MAX||r.h>C_UPLOAD_MAX/n||pitch<n||bytes<n||r.h-1>(bytes-n)/pitch)return G_BAD;rc=comp_lease(c,0);if(rc)return rc;for(y=0;y<r.h;y++)for(x=0;x<n;x++)c->upload_data[y*n+x]=src[y*pitch+x];c->move_id=id;c->move_rect=r;c->upload_pos=0;c->active=4;return G_PENDING;}
static int upload_pump(struct c_comp *c,g_u32 budget){struct g_surface s=c->win[c->move_id].s;struct g_rect r=c->move_rect;g_u32 width=r.w*s.bpp,total=width*r.h;while(budget--&&c->upload_pos<total){g_u32 pos=c->upload_pos,y=pos/width,x=pos%width,n=MIN(128u,width-x);if(p_xfer(&c->q->bank,s.base+(r.y+y)*s.pitch+r.x*s.bpp+x,c->upload_data+pos,n,1))return move_fault(c);c->upload_pos+=n;}if(c->upload_pos<total)return G_PENDING;mark_part(c,&c->win[c->move_id],r);c->active=0;return p_end_direct(c->q);}
int c_fill(struct c_comp *c,g_u32 id,struct g_rect r,g_u32 color){int rc=idle(c);if(rc)return rc;if(!valid(c,id)||!move_rect_ok(c->win[id].s,r))return G_BAD;rc=comp_lease(c,0);if(rc)return rc;c->move_id=id;c->move_rect=r;c->move_color=color;c->move_fill_row=0;c->upload_pos=0;c->fill_rows=0;c->flight=0;c->active=5;return G_PENDING;}
int c_draw_batch(struct c_comp *c,g_u32 id,const struct c_draw *draw,g_u32 n){g_u32 i;int rc=idle(c);if(rc)return rc;if(!valid(c,id)||!draw||!n||n>C_DRAW_MAX)return G_BAD;for(i=0;i<n;i++)if(!move_rect_ok(c->win[id].s,draw[i].r))return G_BAD;if((rc=comp_lease(c,0)))return rc;for(i=0;i<n;i++)c->draw[i]=draw[i];c->glyph_count=n;c->glyph_index=0;c->move_id=id;c->move_rect=c->draw[0].r;c->move_color=c->draw[0].color;c->move_fill_row=c->upload_pos=c->fill_rows=0;c->flight=0;c->active=12;return G_PENDING;}
int c_border(struct c_comp *c,g_u32 id,struct g_rect r,g_u32 t,g_u32 light,g_u32 dark){struct c_draw d[4];g_u32 n=2;int rc=idle(c);if(rc)return rc;if(!valid(c,id)||!move_rect_ok(c->win[id].s,r)||!t||t>r.w/2||t>r.h/2)return G_BAD;d[0]=(struct c_draw){{r.x,r.y,r.w,t},light};d[1]=(struct c_draw){{r.x,r.y+r.h-t,r.w,t},dark};if(r.h>2*t){d[n++]=(struct c_draw){{r.x,r.y+t,t,r.h-2*t},light};d[n++]=(struct c_draw){{r.x+r.w-t,r.y+t,t,r.h-2*t},dark};}return c_draw_batch(c,id,d,n);}
static int fill_pump(struct c_comp *c,g_u32 now,g_u32 budget){struct p_queue *p=c->q;struct g_surface s=c->win[c->move_id].s;struct g_rect r=c->move_rect,a;int rc;while(budget--){if(c->flight){rc=g_poll(p->hw,now);if(rc==G_PENDING)return rc;if(rc!=G_OK)return move_fault(c);c->flight=0;c->move_fill_row+=c->fill_rows;}else if(c->move_fill_row<r.h){g_u32 done=c->move_fill_row,n=MIN(done,r.h-done);if(!c->upload_pos&&n&&p->hw_enabled&&c->threshold!=~0u&&n*r.w*s.bpp>=c->threshold){a=r;a.h=n;p->bank.valid=0;rc=g_copy_between(p->hw,s,s,a,r.x,r.y+done,now);if(rc==G_PENDING){c->fill_rows=n;c->flight=1;return rc;}if(rc==G_OK){c->move_fill_row+=n;continue;}if(rc!=G_UNSUPPORTED&&rc!=G_BAD)return move_fault(c);}if(p->hw_enabled&&g_cpu_access(p->hw,0)!=G_OK)return move_fault(c);{g_u8 buf[128];g_u32 count=MIN(r.w-c->upload_pos,128u/s.bpp),j,k;for(j=0;j<count;j++)for(k=0;k<s.bpp;k++)buf[j*s.bpp+k]=(g_u8)(c->move_color>>(8*k));rc=p_xfer(&p->bank,s.base+(r.y+done)*s.pitch+(r.x+c->upload_pos)*s.bpp,buf,count*s.bpp,1);if(rc)return move_fault(c);c->upload_pos+=count;if(c->upload_pos==r.w){c->upload_pos=0;c->move_fill_row++;}}}if(c->move_fill_row==r.h){mark_part(c,&c->win[c->move_id],r);if(c->active==12&&++c->glyph_index<c->glyph_count){c->move_rect=c->draw[c->glyph_index].r;c->move_color=c->draw[c->glyph_index].color;c->move_fill_row=c->upload_pos=c->fill_rows=0;return G_PENDING;}c->active=0;return p_end_direct(p);}}return G_PENDING;}
static int move_pump(struct c_comp *c,g_u32 now,g_u32 budget){struct p_queue *p=c->q;int rc;while(budget--){if(c->active==3&&c->move_id==C_WINDOWS){g_u32 i,id=C_WINDOWS,base=~0u;for(i=0;i<C_WINDOWS;i++)if(c->win[i].used&&!(c->move_mask&(1u<<i))&&c->win[i].s.base<base){base=c->win[i].s.base;id=i;}if(id==C_WINDOWS){c->active=0;return p_end_direct(p);}c->move_id=id;{struct g_surface a=c->win[id].s,b=a;b.base=c->move_next;move_setup(c,a,b,(struct g_rect){0,0,a.width,a.height},0,0);if(a.base==b.base)c->move_row=a.height;}}if(c->flight){rc=g_poll(p->hw,now);if(rc==G_PENDING)return rc;if(rc!=G_OK)return move_fault(c);c->flight=0;c->move_row=c->move_rect.h;}else if(c->move_row<c->move_rect.h){if(!c->move_started){c->move_started=1;if(p->hw_enabled&&c->threshold!=~0u&&c->move_rect.w*c->move_src.bpp*c->move_rect.h>=c->threshold){p->bank.valid=0;rc=g_copy_between(p->hw,c->move_src,c->move_dst,c->move_rect,c->move_dx,c->move_dy,now);if(rc==G_PENDING){c->flight=1;return rc;}if(rc==G_OK){c->move_row=c->move_rect.h;continue;}if(rc!=G_UNSUPPORTED&&rc!=G_BAD)return move_fault(c);}}if(p->hw_enabled&&g_cpu_access(p->hw,0)!=G_OK)return move_fault(c);rc=move_swrow(c);if(rc==G_PENDING)continue;if(rc)return move_fault(c);c->move_row++;continue;}if(c->active==6){struct g_surface b=c->move_dst;g_u32 y=c->move_fill_row;if(y<b.height){g_u32 x=y<c->move_rect.h?c->move_rect.w:0;if(x<b.width){if(p->hw_enabled&&g_cpu_access(p->hw,0)!=G_OK)return move_fault(c);rc=g_swrect(&p->bank.io,b,(struct g_rect){x,y,b.width-x,1},c->move_color,12);p->bank.valid=0;if(rc)return move_fault(c);}c->move_fill_row++;continue;}mark(c,&c->win[c->move_id]);c->win[c->move_id].s=b;mark(c,&c->win[c->move_id]);c->active=0;return p_end_direct(p);}if(c->active==3){c->win[c->move_id].s.base=c->move_dst.base;c->move_next+=c->move_dst.height*c->move_dst.pitch;c->move_mask|=1u<<c->move_id;c->move_id=C_WINDOWS;continue;}if(c->move_fill.h&&c->move_fill_row<c->move_fill.h){struct g_rect r=c->move_fill;r.y+=c->move_fill_row;r.h=1;rc=g_swrect(&p->bank.io,c->move_dst,r,c->move_color,12);p->bank.valid=0;if(rc)return move_fault(c);c->move_fill_row++;continue;}mark(c,&c->win[c->move_id]);c->active=0;return p_end_direct(p);}return G_PENDING;}
/* Glyph records are kernel-owned at admission and copied into the upload
 * staging union. Validate the entire batch before acquiring the lease. */
int c_glyph_batch(struct c_comp *c,g_u32 id,const struct p_cmd *cmd,g_u32 count){g_u32 i;int rc=idle(c);if(rc)return rc;if(!valid(c,id)||!cmd||!count||count>C_GLYPH_BATCH)return G_BAD;for(i=0;i<count;i++)if(cmd[i].op!=P_GLYPH||cmd[i].rop!=12||cmd[i].transparent>1||cmd[i].r.w>32||cmd[i].r.h>32||!move_rect_ok(c->win[id].s,cmd[i].r))return G_BAD;rc=comp_lease(c,0);if(rc)return rc;for(i=0;i<count;i++)c->glyph_batch[i]=cmd[i];c->glyph_count=count;c->glyph_index=0;c->move_id=id;c->move_row=0;c->move_started=c->threshold==~0u;c->flight=0;c->q->cache_slot=P_CACHE_MAX;c->q->cache_row=0;c->active=7;return G_PENDING;}
static int glyph_pump(struct c_comp *c,g_u32 now,g_u32 budget){struct p_queue *p=c->q;int rc;while(budget--){struct p_cmd *cmd=&c->glyph_batch[c->glyph_index];rc=p_window_glyph_step(p,c->win[c->move_id].s,cmd,now,&c->move_row,&c->flight,&c->move_started);if(rc==G_PENDING){if(c->flight)return rc;continue;}if(rc!=G_OK)return move_fault(c);mark_part(c,&c->win[c->move_id],cmd->r);p->cache_slot=P_CACHE_MAX;p->cache_row=0;c->move_row=0;c->move_started=c->threshold==~0u;c->flight=0;if(++c->glyph_index==c->glyph_count){c->active=0;return p_end_direct(p);}}return G_PENDING;}
/* Compact fixed-font run. Reuse the 512-byte tile staging area and existing
 * progress fields; no persistent extra storage and no per-glyph lease. */
int c_text_run(struct c_comp *c,g_u32 id,g_u32 x,g_u32 y,g_u32 count,g_u32 fg,g_u32 bg,g_u32 transparent,const g_u8 *bits,g_u32 bytes){
 g_u32 i;int rc=idle(c);struct g_rect r;
 if(rc)return rc;
 if(!valid(c,id)||!bits||!count||count>C_TEXT_MAX||transparent>1||bytes<count*16u)return G_BAD;
 r=(struct g_rect){x,y,count*8u,16};
 if(!move_rect_ok(c->win[id].s,r))return G_BAD;
 rc=comp_lease(c,0);if(rc)return rc;
 for(i=0;i<count*16u;i++)c->upload_data[i]=bits[i];
 c->move_rect=r;c->move_id=id;c->move_color=fg;c->move_dx=bg;c->move_dy=transparent;
 c->glyph_count=count;c->glyph_index=0;c->move_row=0;c->move_started=c->threshold==~0u;
 c->flight=0;c->q->cache_slot=P_CACHE_MAX;c->q->cache_row=0;c->upload_pos=0;
 c->active=(!c->q->hw_enabled||transparent||c->move_started||!c->q->cache_count||c->q->cache_w<8||c->q->cache_h<16)?10:9;
 return G_PENDING;
}
static int text_pump(struct c_comp *c,g_u32 now,g_u32 budget){
 struct p_queue *p=c->q;int rc;g_u32 i;
 while(budget--){
  struct p_cmd cmd={0};cmd.op=P_GLYPH;cmd.rop=12;
  cmd.r=(struct g_rect){c->move_rect.x+c->glyph_index*8u,c->move_rect.y,8,16};
  cmd.fg=c->move_color;cmd.bg=c->move_dx;cmd.transparent=c->move_dy;
  for(i=0;i<16;i++)cmd.glyph[i]=c->upload_data[c->glyph_index*16u+i];
  rc=p_window_glyph_step(p,c->win[c->move_id].s,&cmd,now,&c->move_row,&c->flight,&c->move_started);
  if(rc==G_PENDING){if(c->flight)return rc;continue;}
  if(rc!=G_OK)return move_fault(c);
  p->cache_slot=P_CACHE_MAX;p->cache_row=0;c->move_row=0;c->move_started=c->threshold==~0u;c->flight=0;
  if(++c->glyph_index==c->glyph_count){mark_part(c,&c->win[c->move_id],c->move_rect);c->active=0;return p_end_direct(p);}
 }
 return G_PENDING;
}
/* Software runs: scan across glyph boundaries so consecutive foreground
 * pixels are transferred together. Each quantum is at most 128 pixel bytes. */
static int text_sw_pump(struct c_comp *c,g_u32 budget){
 struct p_queue *p=c->q;struct g_surface s=c->win[c->move_id].s;
 g_u8 buf[128],fg[4],bg[4];g_u32 j,a,b,k,n,x,off,row,color;int rc;
 for(j=0;j<s.bpp;j++){fg[j]=(g_u8)(c->move_color>>(8*j));bg[j]=(g_u8)(c->move_dx>>(8*j));}
 while(budget--){
  if(p->hw_enabled&&g_cpu_access(p->hw,0)!=G_OK)return move_fault(c);
  x=c->upload_pos;row=c->move_row;n=MIN(c->move_rect.w-x,(g_u32)sizeof buf/s.bpp);
  off=s.base+(c->move_rect.y+row)*s.pitch+(c->move_rect.x+x)*s.bpp;
  a=0;
  while(a<n){
   if(c->move_dy)while(a<n&&!(c->upload_data[((x+a)/8)*16+row]&(128u>>((x+a)%8))))a++;
   b=a;
   while(b<n){
    color=c->upload_data[((x+b)/8)*16+row]&(128u>>((x+b)%8));
    if(c->move_dy&&!color)break;
    for(k=0;k<s.bpp;k++)buf[(b-a)*s.bpp+k]=color?fg[k]:bg[k];
    b++;
   }
   if(b>a){rc=p_xfer(&p->bank,off+a*s.bpp,buf,(b-a)*s.bpp,1);if(rc)return move_fault(c);}
   a=b;
  }
  c->upload_pos+=n;
  if(c->upload_pos==c->move_rect.w){c->upload_pos=0;if(++c->move_row==16){mark_part(c,&c->win[c->move_id],c->move_rect);c->active=0;return p_end_direct(p);}}
 }
 return G_PENDING;
}
/* Process one preserved row or one exposed row per budget unit.
 * With a growing stride, repack bottom-up; shrinking stride is top-down.
 * Chunk order follows address order, making each overlapping row memmove-safe.
 * No native unequal-pitch alias command is issued. */
static int inplace_pump(struct c_comp *c,g_u32 budget){
 struct p_queue *p=c->q;struct g_surface a=c->move_src,b=c->move_dst;
 g_u8 tmp[128];int rc;
 while(budget--){
  if(c->move_row<c->move_rect.h){
   g_u32 rev=b.pitch>a.pitch,y=rev?c->move_rect.h-1-c->move_row:c->move_row;
   g_u32 sa=a.base+y*a.pitch,da=b.base+y*b.pitch,total=c->move_rect.w*a.bpp,left=total-c->upload_pos;
   if(sa!=da){if(p->hw_enabled&&g_cpu_access(p->hw,0)!=G_OK)return move_fault(c);
    {g_u32 n=MIN(left,(g_u32)sizeof tmp),off=rev?left-n:total-left;
     rc=p_xfer(&p->bank,sa+off,tmp,n,0);if(rc)return move_fault(c);
     rc=p_xfer(&p->bank,da+off,tmp,n,1);if(rc)return move_fault(c);c->upload_pos+=n;if(c->upload_pos<total)continue;
    }
   }
   c->upload_pos=0;c->move_row++;continue;
  }
  if(c->move_fill_row<b.height){g_u32 y=c->move_fill_row++,x=y<c->move_rect.h?c->move_rect.w:0;
   if(x<b.width){if(p->hw_enabled&&g_cpu_access(p->hw,0)!=G_OK)return move_fault(c);
    rc=g_swrect(&p->bank.io,b,(struct g_rect){x,y,b.width-x,1},c->move_color,12);p->bank.valid=0;if(rc)return move_fault(c);
   }
   continue;
  }
  mark(c,&c->win[c->move_id]);c->win[c->move_id].s=b;mark(c,&c->win[c->move_id]);c->active=0;return p_end_direct(p);
 }
 return G_PENDING;
}
/* Pattern seed + horizontal and vertical doubling. Only fully initialized
 * source pixels are copied. If unsupported, overwrite the entire rectangle
 * from the immutable tile; never retry after a partial engine fault. */
int c_pattern(struct c_comp *c,g_u32 id,struct g_rect r,g_u32 tw,g_u32 th,
              const g_u8 *bits,g_u32 pitch,g_u32 bytes){
 g_u32 y,x,n;int rc=idle(c);if(rc)return rc;
 if(!valid(c,id)||!bits||!tw||tw>8||!th||th>8||!move_rect_ok(c->win[id].s,r))return G_BAD;
 n=tw*c->win[id].s.bpp;
 if(pitch<n||bytes<n||th-1>(bytes-n)/pitch)return G_BAD;
 rc=comp_lease(c,0);if(rc)return rc;
 for(y=0;y<th;y++)for(x=0;x<n;x++)c->upload_data[y*n+x]=bits[y*pitch+x];
 c->move_id=id;c->move_rect=r;c->move_dx=tw;c->move_dy=th;
 c->move_row=0;c->upload_pos=0;c->flight=0;
 c->move_started=(!c->q->hw_enabled||c->threshold==~0u||r.w*r.h*c->win[id].s.bpp<c->threshold)?3:0;
 c->active=11;return G_PENDING;
}
static int pattern_pump(struct c_comp *c,g_u32 now,g_u32 budget){
 struct p_queue *p=c->q;struct g_surface s=c->win[c->move_id].s;
 struct g_rect r=c->move_rect,a;g_u32 tw=c->move_dx,th=c->move_dy;
 g_u32 seedw=MIN(tw,r.w),seedh=MIN(th,r.h),n,x,y,k,off,dx,dy;g_u8 buf[128];int rc;
 while(budget--){
  if(c->flight){rc=g_poll(p->hw,now);if(rc==G_PENDING)return rc;if(rc!=G_OK)return move_fault(c);c->flight=0;
   if(c->move_started==1)c->upload_pos+=c->fill_rows;else c->move_row+=c->fill_rows;
  }else if(c->move_started==0){
   if(g_cpu_access(p->hw,0)!=G_OK)return move_fault(c);
   y=c->move_row;off=s.base+(r.y+y)*s.pitch+r.x*s.bpp;
   if(p_xfer(&p->bank,off,c->upload_data+y*tw*s.bpp,seedw*s.bpp,1))return move_fault(c);
   if(++c->move_row==seedh){c->move_started=1;c->upload_pos=seedw;}
  }else if(c->move_started==1||c->move_started==2){
   if(c->move_started==1){
    if(c->upload_pos==r.w){c->move_started=2;continue;}
    n=MIN(c->upload_pos,r.w-c->upload_pos);a=(struct g_rect){r.x,r.y,n,seedh};dx=r.x+c->upload_pos;dy=r.y;
   }else{
    if(c->move_row==r.h)goto done;
    n=MIN(c->move_row,r.h-c->move_row);a=(struct g_rect){r.x,r.y,r.w,n};dx=r.x;dy=r.y+c->move_row;
   }
   p->bank.valid=0;rc=g_copy_between(p->hw,s,s,a,dx,dy,now);
   if(rc==G_PENDING){c->fill_rows=n;c->flight=1;return rc;}
   if(rc==G_OK){if(c->move_started==1)c->upload_pos+=n;else c->move_row+=n;continue;}
   if(rc!=G_BAD&&rc!=G_UNSUPPORTED)return move_fault(c);
   c->move_started=3;c->move_row=c->upload_pos=0;
  }else{
   if(p->hw_enabled&&g_cpu_access(p->hw,0)!=G_OK)return move_fault(c);
   x=c->upload_pos;y=c->move_row;n=MIN(r.w-x,128u/s.bpp);
   for(k=0;k<n;k++){g_u32 i,j=((y%th)*tw+(x+k)%tw)*s.bpp;for(i=0;i<s.bpp;i++)buf[k*s.bpp+i]=c->upload_data[j+i];}
   off=s.base+(r.y+y)*s.pitch+(r.x+x)*s.bpp;
   if(p_xfer(&p->bank,off,buf,n*s.bpp,1))return move_fault(c);
   c->upload_pos+=n;if(c->upload_pos==r.w){c->upload_pos=0;if(++c->move_row==r.h)goto done;}
  }
 }
 return G_PENDING;
 done:mark_part(c,&c->win[c->move_id],r);c->active=0;return p_end_direct(p);
}
int c_pump(struct c_comp *c,g_u32 now,g_u32 budget){struct p_queue *p;struct c_window *w;g_u8 buf[128];g_u32 sx,sy,n,j,k,off,dst,bpp;int rc;if(!c||!c->q)return G_BAD;if(!c->active)return idle(c);if(c->active==4)return upload_pump(c,budget);if(c->active==5||c->active==12)return fill_pump(c,now,budget);if(c->active==7)return glyph_pump(c,now,budget);if(c->active==8)return inplace_pump(c,budget);if(c->active==9)return text_pump(c,now,budget);if(c->active==10)return text_sw_pump(c,budget);if(c->active==11)return pattern_pump(c,now,budget);if(c->active!=1)return move_pump(c,now,budget);p=c->q;bpp=c->target.bpp;while(budget--){if(c->flight){rc=g_poll(p->hw,now);if(rc==G_PENDING)return rc;if(rc!=G_OK)return fault(c,rc);c->flight=0;advance(c);}else if(c->region<c->damage.count){if(!c->run){plan(c);if(c->owner>=0&&!c->overlay&&!c->cursor_span&&p->hw_enabled&&c->threshold!=~0u&&c->run*bpp*c->band>=c->threshold){w=&c->win[c->owner];sx=c->x-(g_u32)w->x;sy=c->y-(g_u32)w->y;rc=g_copy_between(p->hw,w->s,c->target,(struct g_rect){sx,sy,c->run,c->band},c->x,c->y,now);if(rc==G_PENDING){c->flight=1;return rc;}if(rc!=G_OK)return fault(c,rc);advance(c);continue;}}/* one bounded pixel chunk per software work unit */if(p->hw_enabled&&(rc=g_cpu_access(p->hw,0)))return fault(c,rc);dst=c->target.base+(c->y+c->row)*c->target.pitch+c->x*bpp;off=c->upload_pos;{n=MIN(c->run*bpp-off,(g_u32)sizeof buf/bpp*bpp);if(!c->overlay&&c->owner>=0){w=&c->win[c->owner];sx=c->x-(g_u32)w->x;sy=c->y-(g_u32)w->y;rc=p_xfer(&p->bank,w->s.base+(sy+c->row)*w->s.pitch+sx*bpp+off,buf,n,0);if(rc)return fault(c,rc);}else if(!c->overlay)for(j=0;j<n;j+=bpp)for(k=0;k<bpp;k++)buf[j+k]=(g_u8)(c->bg>>(8*k));if(c->overlay||c->cursor_span){rc=overlay_chunk(c,off,buf,n);if(rc)return fault(c,rc);}rc=p_xfer(&p->bank,dst+off,buf,n,1);if(rc)return fault(c,rc);}c->upload_pos+=n;if(c->upload_pos==c->run*bpp){c->upload_pos=0;if(++c->row==c->band)advance(c);}}if(c->region==c->damage.count){c->active=0;c->damage.count=0;return p_end_direct(p);}}return G_PENDING;}

/* Render into back page first; only swap damage history after a successful latch.
 * A pending retrace leaves both histories and target unchanged. */
int c_present(struct c_comp *c,struct p_pages *pg){struct d_tracker old;int rc=idle(c);if(rc)return rc;if(!pg||!pg->active||pg->q!=c->q||!c->double_buffer||!same_target(c->target,c->q->s)||c->target.base!=pg->back)return G_BAD;if(c->damage.count)return G_BUSY;rc=p_present(pg);if(rc==G_PENDING)return rc;if(rc!=G_OK)return fault(c,rc);old=c->damage;c->damage=c->other_damage;c->other_damage=old;c->target=c->q->s;return G_OK;}
