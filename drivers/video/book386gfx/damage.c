#include "damage.h"
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
int d_init(struct d_tracker *d,g_u32 w,g_u32 h){if(!d||!w||!h)return G_BAD;d->width=w;d->height=h;d->count=0;return G_OK;}
void d_full(struct d_tracker *d){if(d){d->count=1;d->rect[0]=(struct g_rect){0,0,d->width,d->height};}}
int d_add(struct d_tracker *d,struct g_rect r){g_u32 i,x,y,ex,ey;struct g_rect a;if(!d||!r.w||!r.h||r.x>=d->width||r.y>=d->height||r.w>d->width-r.x||r.h>d->height-r.y)return G_BAD;
for(i=0;i<d->count;){a=d->rect[i];if(r.x>a.x+a.w||a.x>r.x+r.w||r.y>a.y+a.h||a.y>r.y+r.h){i++;continue;}x=MIN(r.x,a.x);y=MIN(r.y,a.y);ex=MAX(r.x+r.w,a.x+a.w);ey=MAX(r.y+r.h,a.y+a.h);r=(struct g_rect){x,y,ex-x,ey-y};d->rect[i]=d->rect[--d->count];i=0;}
if(d->count==D_SLOTS)d_full(d);else d->rect[d->count++]=r;return G_OK;}
g_u32 d_threshold(g_u32 setup,g_u32 savings){if(!savings)return ~0u;return setup/savings+(setup%savings!=0);}
