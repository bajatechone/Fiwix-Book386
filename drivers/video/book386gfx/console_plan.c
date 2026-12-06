#include "console_plan.h"
int c_scroll_plan(struct g_surface s,g_u32 cols,g_u32 cw,g_u32 ch,g_u32 top,g_u32 bottom,g_u32 rows,int down,g_u32 bg,struct a_cmd out[2],g_u32 *count){g_u32 w,y,h,d,n=0;struct a_cmd a={0},f={0};if(!out||!count||!cols||!cw||!ch||cols>s.width/cw||top>=bottom||bottom>s.height/ch||(down!=0&&down!=1))return G_BAD;if(!rows){*count=0;return G_OK;}w=cols*cw;y=top*ch;h=(bottom-top)*ch;d=rows>=bottom-top?h:rows*ch;
if(d<h){a.version=A_VERSION;a.op=P_COPY;a.rop=12;a.x=a.dx=0;a.y=down?y:y+d;a.dy=down?y+d:y;a.w=w;a.h=h-d;out[n++]=a;}
f.version=A_VERSION;f.op=P_FILL;f.rop=12;f.x=0;f.y=down?y:y+h-d;f.w=w;f.h=d;f.fg=bg;out[n++]=f;*count=n;return G_OK;}
