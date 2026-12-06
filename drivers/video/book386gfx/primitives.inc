/* Transparent sprites: skip key pixels without VRAM reads; write contiguous runs. */
static int sprite_row(struct p_queue *p,const struct p_cmd *c,g_u32 row){
 g_u8 buf[128];g_u32 b=p->s.bpp,w=c->r.w,x=0,a,n,i,j,t=c->rop;
 const g_u8 *src=c->glyph+row*w*b;int direct=t==0||t==3||t==12||t==15,rc,key;
 while(x<w){a=x;for(;x<w;x++){key=c->transparent;for(j=0;j<b&&key;j++)if(src[x*b+j]!=(g_u8)(c->bg>>(8*j)))key=0;if(key)break;}
 n=x-a;if(n){g_u32 off=address(p->s,c->r.x+a,c->r.y+row);if(t==12){if((rc=p_xfer(&p->bank,off,(g_u8 *)(src+a*b),n*b,1)))return rc;}else{if(!direct&&(rc=p_xfer(&p->bank,off,buf,n*b,0)))return rc;for(i=0;i<n*b;i++)buf[i]=(g_u8)g_rop(src[a*b+i],direct?0:buf[i],t);if((rc=p_xfer(&p->bank,off,buf,n*b,1)))return rc;}}if(x<w)x++;}return G_OK;}
/* Clip Bresenham samples, not rounded endpoints. Each quantum <=32 samples. */
static int line_quantum(struct p_queue *p,const struct p_cmd *c){
 int i,x,y,e2,done=0,runx=0,runy=0,last=0,n=0,rc;struct p_cmd f;
 if(!p->line_started){
 g_u32 dx=(g_u32)(c->x1>=c->x0?c->x1-c->x0:c->x0-c->x1),dy=(g_u32)(c->y1>=c->y0?c->y1-c->y0:c->y0-c->y1),major=dx>=dy?dx:dy,k=0,lastk=major,xsteps,ysteps,a,b;
 int start=dx>=dy?c->x0:c->y0,end=dx>=dy?c->x1:c->y1,high=(int)MIN((dx>=dy?p->s.width:p->s.height)-1,32767u);
 /* Skip invisible leading/trailing major-axis samples exactly. 16-bit endpoints
  * bound products to 65535^2 + 32767, fitting a 32-bit unsigned word. */
 if((start<0&&end<0)||(start>high&&end>high)||(c->x0<0&&c->x1<0)||(c->y0<0&&c->y1<0)||(c->x0>=0&&c->x1>=0&&(g_u32)c->x0>=p->s.width&&(g_u32)c->x1>=p->s.width)||(c->y0>=0&&c->y1>=0&&(g_u32)c->y0>=p->s.height&&(g_u32)c->y1>=p->s.height))return G_OK;
 if(start<=end){if(start<0)k=(g_u32)-start;if(end>high)lastk=(g_u32)(high-start);}else{if(start>high)k=(g_u32)(start-high);if(end<0)lastk=(g_u32)start;}
 if(k>lastk)return G_OK;
 xsteps=dx==major?k:(k*dx+major/2)/major;ysteps=dy==major?k:(k*dy+major/2)/major;
 p->lsx=c->x0<c->x1?1:-1;p->lsy=c->y0<c->y1?1:-1;p->lx=c->x0+p->lsx*(int)xsteps;p->ly=c->y0+p->lsy*(int)ysteps;
 p->ldx=(int)dx;p->ldy=-(int)dy;a=ysteps*dx;b=xsteps*dy;p->lerr=(int)dx-(int)dy+(a>=b?(int)(a-b):-(int)(b-a));p->line_left=lastk-k+1;p->line_started=1;
 }
 f=*c;f.op=P_FILL;for(i=0;i<32;i++){x=p->lx;y=p->ly;if(n&&(y!=runy||x!=last+p->lsx||x<0||(g_u32)x>=p->s.width)){f.r=(struct g_rect){(g_u32)(runx<last?runx:last),(g_u32)runy,(g_u32)n,1};if((rc=paint(p,&f,0)))return rc;n=0;}
 if(x>=0&&y>=0&&(g_u32)x<p->s.width&&(g_u32)y<p->s.height){if(!n){runx=x;runy=y;}last=x;n++;}if(--p->line_left==0){done=1;break;}e2=2*p->lerr;if(e2>=p->ldy){p->lerr+=p->ldy;p->lx+=p->lsx;}if(e2<=p->ldx){p->lerr+=p->ldx;p->ly+=p->lsy;}}
 if(n){f.r=(struct g_rect){(g_u32)(runx<last?runx:last),(g_u32)runy,(g_u32)n,1};if((rc=paint(p,&f,0)))return rc;}return done?G_OK:G_PENDING;}
