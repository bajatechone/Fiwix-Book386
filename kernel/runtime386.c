#include <fiwix/config.h>
#ifdef CONFIG_MATH_EMULATION
/* Integer-only 64-bit division helpers for i386, using the native 32-bit DIV.
 * Original implementation for Fiwix; distributed under the Fiwix License.
 * No dependency on host libgcc division routines. */
typedef unsigned long long u64;
typedef long long s64;
typedef unsigned int u32;
static u32 div32(u32 hi, u32 lo, u32 d, u32 *r)
{
    u32 q, rem;
    __asm__ volatile ("divl %4" : "=&a"(q), "=&d"(rem) : "0"(lo), "1"(hi), "rm"(d) : "cc");
    *r=rem; return q;
}
u64 __udivmoddi4(u64 n, u64 d, u64 *r)
{
    u32 q=0, lo=(u32)n, hi=(u32)(n>>32), dh=(u32)(d>>32), dl=(u32)d, rem, qh, ql;
    unsigned int shift;
    if(!dh){
        /* d=0 intentionally raises the architectural divide exception. */
        if(hi<dl){ql=div32(hi,lo,dl,&rem); if(r)*r=rem; return ql;}
        qh=div32(0,hi,dl,&rem); ql=div32(rem,lo,dl,&rem);
        if(r)*r=rem;
        return ((u64)qh<<32)|ql;
    }
    if(n>=d){
        /* Normalized Knuth quotient estimate. At most two corrections;
         * avoids a 32-step shift/subtract loop on the 386. */
        u32 d1,d0,n2,n1,n0,rhat,old;
        u64 product;
        shift=__builtin_clz(dh);
        if(!shift){q=1;n-=d;}
        else{
            d1=(dh<<shift)|(dl>>(32-shift));d0=dl<<shift;
            n2=hi>>(32-shift);n1=(hi<<shift)|(lo>>(32-shift));n0=lo<<shift;
            q=div32(n2,n1,d1,&rhat);
            product=(u64)q*d0;
            while(product>(((u64)rhat<<32)|n0)){
                q--;product-=d0;old=rhat;rhat+=d1;if(rhat<old)break;
            }
            /* q*d <= n after correction, so the low 64-bit product is exact. */
            product=(u64)q*dl+((u64)(q*dh)<<32);
            n-=product;
        }
    }
    if(r)*r=n;
    return q;
}
u64 __udivdi3(u64 a,u64 b){return __udivmoddi4(a,b,(u64 *)0);}
u64 __umoddi3(u64 a,u64 b){u64 r;__udivmoddi4(a,b,&r);return r;}
s64 __divdi3(s64 a,s64 b)
{
    u64 ua=(u64)a,ub=(u64)b,q;
    if(a<0)ua=0-ua;
    if(b<0)ub=0-ub;
    q=__udivmoddi4(ua,ub,(u64 *)0);
    return (s64)(((a<0)!=(b<0))?0-q:q);
}
s64 __moddi3(s64 a,s64 b)
{
    u64 ua=(u64)a,ub=(u64)b,r;
    if(a<0)ua=0-ua;
    if(b<0)ub=0-ub;
    __udivmoddi4(ua,ub,&r);return (s64)(a<0?0-r:r);
}

#endif
