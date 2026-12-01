/* Experimental x87 subset, intended for testing on a disposable Fiwix image.
 * Distributed under the Fiwix License. Requires Berkeley SoftFloat 3e (BSD).
 * Included at end of compat386.c to reuse its guarded address decoder.
 * No kernel-mode emulation or shared/device writes; partial unmasked support.
 */
#ifdef CONFIG_MATH_EMULATION
#include <fiwix/sched.h>
#include <fiwix/process.h>
#ifdef CONFIG_MATH_PROFILE
#include <fiwix/stdio.h>
#endif
#define LITTLEENDIAN 1
#include "../softfloat/source/include/softfloat.h"
#define M_C0 0x0100U
#define M_C1 0x0200U
#define M_C2 0x0400U
#define M_C3 0x4000U
#define M_CC (M_C0|M_C1|M_C2|M_C3)
static void m_init(struct math387_state *s)
{
    int i;
    for(i=0;i<8;i++) {s->sig[i]=0; s->exp[i]=0;}
    s->cw=0x037f; s->sw=0; s->tag=0xffff; s->ip=s->dp=0;
    s->cs=s->ds=s->fop=0; s->top=0; s->used=0; s->initialized=1;
}
static int m_get_raw(struct math387_state *s,int i,extFloat80_t *v)
{
    i=(s->top+i)&7;
    if(!(s->used&(1U<<i))) return -1;
    v->signif=s->sig[i]; v->signExp=s->exp[i]; return 0;
}
/* Masked stack underflow: indefinite, IE+SF, C1 clear. */
static void m_indefinite(extFloat80_t *v)
{v->signif=0xc000000000000000ULL;v->signExp=0xffff;}
static int m_get(struct math387_state *s,int i,extFloat80_t *v)
{
    if(!m_get_raw(s,i,v))return 0;
    s->sw=(s->sw&~M_C1)|0x41;
    if(!(s->cw&1))return -1; m_indefinite(v);return 0;
}
static unsigned int m_tag(const extFloat80_t *v)
{
    unsigned int e=v->signExp&0x7fff;
    if(!e&&!v->signif)return 1;
    if(!e||e==0x7fff||!(v->signif>>63))return 2;
    return 0;
}
static void m_free(struct math387_state *s,int i)
{
    i=(s->top+i)&7;s->used&=~(1U<<i);s->tag|=3U<<(2*i);
}
static void m_set(struct math387_state *s,int i,const extFloat80_t *v)
{
    i=(s->top+i)&7; s->sig[i]=v->signif; s->exp[i]=v->signExp; s->used|=1U<<i;
    s->tag=(s->tag&~(3U<<(2*i)))|(m_tag(v)<<(2*i));
}
static int m_push(struct math387_state *s,const extFloat80_t *v)
{
    int t=(s->top+7)&7;
    if(s->used&(1U<<t)) {
        extFloat80_t indefinite;
        s->sw|=0x41|M_C1;
        if(!(s->cw&1))return -1;m_indefinite(&indefinite);
        s->top=t;m_set(s,0,&indefinite);return 0;
    }
    s->top=t; m_set(s,0,v); return 0;
}
static int m_pop(struct math387_state *s)
{
    if(!(s->used&(1U<<s->top))){s->sw=(s->sw&~M_C1)|0x41;if(!(s->cw&1))return -1;}
    m_free(s,0); s->top=(s->top+1)&7; return 0;
}
static void m_update_pending(struct math387_state *s)
{
    if(s->sw&~s->cw&0x3fU)s->sw|=0x8080U;else s->sw&=~0x8080U;
}
static unsigned int m_status(struct math387_state *s)
{
    return (s->sw&~0x3800U)|((unsigned int)s->top<<11);
}
static unsigned long long m_load(const unsigned char *b,int n)
{
    unsigned int lo,hi;
    unsigned short w;
    switch(n){
    case 1:return b[0];
    case 2:__builtin_memcpy(&w,b,2);return w;
    case 4:__builtin_memcpy(&lo,b,4);return lo;
    case 8:__builtin_memcpy(&lo,b,4);__builtin_memcpy(&hi,b+4,4);return ((unsigned long long)hi<<32)|lo;
    default:return 0;
    }
}
static void m_store(unsigned char *b,int n,unsigned long long v)
{
    unsigned int lo=(unsigned int)v,hi=(unsigned int)(v>>32);
    unsigned short w=(unsigned short)v;
    switch(n){case 1:b[0]=(unsigned char)v;break;
    case 2:__builtin_memcpy(b,&w,2);break;
    case 4:__builtin_memcpy(b,&lo,4);break;
    case 8:__builtin_memcpy(b,&lo,4);__builtin_memcpy(b+4,&hi,4);break;}

}
/* Legacy protected-mode environment formats, 14/28-byte env and 94/108
 * byte save area. Reserved fields are written as all ones, as on x87.
 * Pending status is serialized; full environment parity is not established. */
static void m_env_store(struct math387_state *s,unsigned char *p,int word)
{
    int i,n=word?14:28;
    for(i=0;i<n;i++)p[i]=0xff;
    if(word){
        m_store(p,2,s->cw);m_store(p+2,2,m_status(s));m_store(p+4,2,s->tag);
        m_store(p+6,2,s->ip);m_store(p+8,2,s->cs);m_store(p+10,2,s->dp);m_store(p+12,2,s->ds);
    }else{
        m_store(p,2,s->cw);m_store(p+4,2,m_status(s));m_store(p+8,2,s->tag);
        m_store(p+12,4,s->ip);m_store(p+16,2,s->cs);m_store(p+18,2,s->fop&0x7ff);
        m_store(p+20,4,s->dp);m_store(p+24,2,s->ds);
    }
}
static int m_env_load(struct math387_state *s,const unsigned char *p,int word)
{
    unsigned int cw=(unsigned int)m_load(p,2),sw=(unsigned int)m_load(p+(word?2:4),2);
    int i;
    if((cw&0x300)==0x100)return -1;
    s->cw=(unsigned short)cw;s->sw=(unsigned short)(sw&~0x3800U);s->top=(sw>>11)&7;
    s->tag=(unsigned short)m_load(p+(word?4:8),2);s->used=0;
    for(i=0;i<8;i++)if(((s->tag>>(2*i))&3)!=3)s->used|=1U<<i;
    if(word){s->ip=(unsigned int)m_load(p+6,2);s->cs=(unsigned short)m_load(p+8,2);
        s->dp=(unsigned int)m_load(p+10,2);s->ds=(unsigned short)m_load(p+12,2);s->fop=0;}
    else{s->ip=(unsigned int)m_load(p+12,4);s->cs=(unsigned short)m_load(p+16,2);
        s->fop=(unsigned short)m_load(p+18,2)&0x7ff;s->dp=(unsigned int)m_load(p+20,4);s->ds=(unsigned short)m_load(p+24,2);}
    m_update_pending(s);return 0;
}
static void m_registers_store(struct math387_state *s,unsigned char *p)
{
    int i,j;
    for(i=0;i<8;i++){j=(s->top+i)&7;m_store(p+i*10,8,s->sig[j]);m_store(p+i*10+8,2,s->exp[j]);}
}
static void m_registers_load(struct math387_state *s,const unsigned char *p)
{
    int i,j;
    for(i=0;i<8;i++){j=(s->top+i)&7;s->sig[j]=m_load(p+i*10,8);s->exp[j]=(unsigned short)m_load(p+i*10+8,2);}
}
/* Validate all bytes before an access. The final recheck is under CLI. */
static int m_prepare(unsigned int a,int n,int w,struct sigcontext *sc,int nofault)
{
    unsigned int end;
    if(n<=0 || a>=PAGE_OFFSET || (unsigned int)n>PAGE_OFFSET-a) return -1;
    end=a+n-1;
    /* All implemented operands are <= 108 bytes. Check endpoints, not bytes.
     * Fiwix VMAs and PTE protections are page-granular. */
    if(nofault) return 0; /* the final locked check will not fault in pages */
    if(compat386_prepare_user_page(a,w,sc))return -1;
    if((a&PAGE_MASK)!=(end&PAGE_MASK)&&compat386_prepare_user_page(end,w,sc))return -1;
    return 0;
}
static int m_ready(unsigned int a,int n,int w)
{
    unsigned int end=a+n-1;
    return compat386_user_page_ready(a,w) &&
        ((a&PAGE_MASK)==(end&PAGE_MASK) || compat386_user_page_ready(end,w));
}
static void m_copy(unsigned char *dst,const unsigned char *src,int n)
{
    /* All user pages have been validated under CLI by the caller. */
    while(n>=4){__builtin_memcpy(dst,src,4);dst+=4;src+=4;n-=4;}
    while(n--)*dst++=*src++;
}
static void m_sf_begin(struct math387_state *s)
{
    static const unsigned char rounds[4]={softfloat_round_near_even,softfloat_round_min,softfloat_round_max,softfloat_round_minMag};
    softfloat_roundingMode=rounds[(s->cw>>10)&3];
    extF80_roundingPrecision=(s->cw&0x300)==0?32:((s->cw&0x300)==0x200?64:80);
    softfloat_exceptionFlags=0;
}
/* Translate SoftFloat exception bits to the x87 sticky status word.
 * Some special instructions and exception combinations still fail closed.
 */
static int m_sf_end(struct math387_state *s)
{
    unsigned int x=0,f=softfloat_exceptionFlags;
    if(f&softfloat_flag_invalid)x|=1;
    if(f&softfloat_flag_infinite)x|=4;
    if(f&softfloat_flag_overflow)x|=8;
    if(f&softfloat_flag_underflow)x|=16;
    if(f&softfloat_flag_inexact)x|=32;
    s->sw|=x;return (x&~s->cw)?-1:0;
}
/* Finite and infinity comparisons, signed zero and quiet FUCOM NaNs.
 * Signaling comparisons are rejected until masked exception support is complete. */
static void m_denormal(struct math387_state *s,const extFloat80_t *a)
{if(!(a->signExp&0x7fff)&&a->signif)s->sw|=2;}
/* Classify binary80 without invoking the arithmetic backend. Pseudo-denormals
 * represent the same values as exponent 1. Unsupported encodings are invalid. */
static int m_class(const extFloat80_t *a)
{
    unsigned int e=a->signExp&0x7fffU;
    if(!e)return !a->signif?0:2;
    if(!(a->signif>>63))return 5;
    if(e!=0x7fff)return 1;
    if(a->signif==0x8000000000000000ULL)return 3;
    return (a->signif&0x4000000000000000ULL)?4:5;
}
static int m_compare(struct math387_state *s,const extFloat80_t *a,const extFloat80_t *b,int quiet)
{
    int ac=m_class(a),bc=m_class(b),lt=0,eq=0,as=a->signExp>>15,bs=b->signExp>>15;
    unsigned int ae=a->signExp&0x7fff,be=b->signExp&0x7fff;
    if(ac>=4||bc>=4){
        if(!quiet||ac==5||bc==5){s->sw|=1;if(!(s->cw&1))return -1;}
        s->sw=(s->sw&~M_CC)|M_C0|M_C2|M_C3;return 0;
    }
    if(ac==2||bc==2){s->sw|=2;if(!(s->cw&2))return -1;}
    if(!ae&&a->signif)ae=1;
    if(!be&&b->signif)be=1;
    if(ac==0&&bc==0)eq=1;
    else if(as!=bs)lt=as;
    else if(ae==be&&a->signif==b->signif)eq=1;
    else {lt=ae<be||(ae==be&&a->signif<b->signif);if(as)lt=!lt;}
    s->sw&=~M_CC;
    if(eq)s->sw|=M_C3;else if(lt)s->sw|=M_C0;
    return 0;
}
/* 80387 constant ROM, nearest-even 80-bit encodings. FLD constants obey RC;
 * directed rounding is implemented for the positive irrational constants. */
static int m_constant(struct math387_state *s,int op,extFloat80_t *v)
{
    static const unsigned long long sigs[]={0x8000000000000000ULL,0xd49a784bcd1b8afeULL,0xb8aa3b295c17f0bcULL,0xc90fdaa22168c235ULL,0x9a209a84fbcff799ULL,0xb17217f7d1cf79acULL,0};
    static const unsigned short exps[]={0x3fff,0x4000,0x3fff,0x4000,0x3ffd,0x3ffe,0};
    int i=op-0xe8;
    unsigned int rc=(s->cw>>10)&3;
    if(i<0||i>6)return -1;
    v->signif=sigs[i];v->signExp=exps[i];
    /* Positive irrational constants: directed rounding of the ROM value.
     * log2(10) rounds down in nearest mode, the other four round up. */
    if(i>0&&i<6){if(rc==2&&i==1)v->signif++;else if((rc==1||rc==3)&&i!=1)v->signif--;}
    return 0;
}
/* FPREM and FPREM1, integer significand reduction for finite normal values.
 * Partial reductions use N=63, an allowed x87 choice. Quotient bits are
 * from the magnitude, as on a physical 387. No floating-point division. */
static int m_remainder(struct math387_state *s,int nearest,extFloat80_t *a,const extFloat80_t *b)
{
    unsigned long long r,d=b->signif;extFloat80_t original=*a;
    unsigned int q=0,sgn=a->signExp&0x8000U;
    int ae=a->signExp&0x7fff,be=b->signExp&0x7fff,delta,steps,ex,partial;
    int ac=m_class(a),bc=m_class(b);
    if(ac>=4||bc>=4){
        if(ac==5||bc==5)s->sw|=1;
        if(ac>=4&&bc>=4){extFloat80_t z;extF80M_add(a,b,&z);*a=z;}
        else if(ac>=4){if(ac==5){if(ae==0x7fff&&(a->signif>>63))a->signif|=0x4000000000000000ULL;else m_indefinite(a);}}
        else {*a=*b;if(bc==5){if(be==0x7fff&&(b->signif>>63))a->signif|=0x4000000000000000ULL;else m_indefinite(a);}}
        s->sw&=~M_C2;return 0;
    }
    if(ac==3||bc==0){s->sw|=1;m_indefinite(a);s->sw&=~M_C2;return 0;}
    if(ac==2||bc==2)s->sw|=2;
    if(!a->signif||bc==3){if(ac==2&&(a->signif>>63))a->signExp|=1;s->sw&=~M_CC;return 0;}
    if(!ae){ae=1;while(!(a->signif>>63)){a->signif<<=1;ae--;}}
    if(!be){be=1;while(!(d>>63)){d<<=1;be--;}}
    delta=ae-be;
    partial=delta>=64;
    if(delta<0){
        if(nearest&&delta==-1&&a->signif>d){
            r=(d<<1)-a->signif;ex=ae;sgn^=0x8000U;q=1;
        }else {*a=original;if(ac==2&&(a->signif>>63))a->signExp|=1;s->sw&=~M_CC;return 0;}
    }else{
        steps=partial?63:delta;ex=ae-steps;
        r=a->signif;
        if(r>=d){r-=d;q=1;}
        while(steps--){
            unsigned int carry=(unsigned int)(r>>63);
            r<<=1;q=(q<<1)&7;
            if(carry||r>=d){r-=d;q|=1;}
        }
        if(!partial&&nearest&&(r>d-r||(r==d-r&&(q&1)))){
            r=d-r;sgn^=0x8000U;q=(q+1)&7;
        }
    }
    if(!r){a->signExp=(unsigned short)sgn;a->signif=0;}
    else{
        while(!(r>>63)){r<<=1;ex--;}
        /* Exact subnormal result: don't discard any significant bits. */
        if(ex<=0){int shift=1-ex;if(shift>=64||(r&((1ULL<<shift)-1)))return -1;r>>=shift;ex=0;}
        a->signif=r;a->signExp=(unsigned short)(sgn|ex);
    }
    if(partial)s->sw|=M_C2;
    else {s->sw&=~M_CC;if(q&4)s->sw|=M_C0;if(q&2)s->sw|=M_C3;if(q&1)s->sw|=M_C1;}
    return 0;
}
/* Exact finite-normal shortcuts. No rounding, underflow, overflow, or
 * exception behavior is bypassed: all other cases go to SoftFloat. */
static int m_exact_precision(unsigned long long sig)
{
    unsigned int p=extF80_roundingPrecision;
    return p==80 || (p==64 && !(sig&0x7ffULL)) || (p==32 && !(sig&0xffffffffffULL));
}
static int m_normal(const extFloat80_t *a)
{return (a->signExp&0x7fff)>0 && (a->signExp&0x7fff)<0x7fff && (a->signif>>63);}
static int m_fast_arith(int op,const extFloat80_t *a,const extFloat80_t *b,extFloat80_t *z)
{
    int ea,eb,e,d; unsigned long long sa,sb,r;
    extFloat80_t neg; const extFloat80_t *t;
    if(op==7){t=a;a=b;b=t;op=6;}
    if(op==5){t=a;a=b;b=t;op=4;}
    if(op==4){neg=*b;neg.signExp^=0x8000;b=&neg;op=0;}
    /* Exact addition with zero; two zeros are left to SoftFloat (sign rules). */
    if(op==0){
        if(!a->signif&&!(a->signExp&0x7fff)&&m_normal(b)&&m_exact_precision(b->signif)){*z=*b;return 1;}
        if(!b->signif&&!(b->signExp&0x7fff)&&m_normal(a)&&m_exact_precision(a->signif)){*z=*a;return 1;}
    }
    if(!m_normal(a)||!m_normal(b))return 0;
    if(op==1&&a->signif==0x8000000000000000ULL){t=a;a=b;b=t;}
    ea=a->signExp&0x7fff;eb=b->signExp&0x7fff;
    if((op==1||op==6)&&b->signif==0x8000000000000000ULL&&m_exact_precision(a->signif)){
        e=op==1?ea+eb-0x3fff:ea-eb+0x3fff;
        if(e<=0||e>=0x7fff)return 0;
        z->signif=a->signif;z->signExp=(unsigned short)(e|((a->signExp^b->signExp)&0x8000));return 1;
    }
    /* Exact 32-by-32 significand products, common with integer inputs. */
    if(op==1&&!(unsigned int)a->signif&&!(unsigned int)b->signif){
        r=(unsigned long long)(unsigned int)(a->signif>>32)*(unsigned int)(b->signif>>32);
        e=ea+eb-0x3fff+1;
        if(!(r>>63)){r<<=1;e--;}
        if(e<=0||e>=0x7fff||!m_exact_precision(r))return 0;
        z->signif=r;z->signExp=(unsigned short)(e|((a->signExp^b->signExp)&0x8000));return 1;
    }
    if(op!=0)return 0;
    if(ea<eb||(ea==eb&&a->signif<b->signif)){t=a;a=b;b=t;e=ea;ea=eb;eb=e;}
    d=ea-eb;if(d>=64)return 0;
    sa=a->signif;sb=b->signif;
    if(d&&(sb&((1ULL<<d)-1)))return 0;
    sb>>=d;e=ea;
    if((a->signExp^b->signExp)&0x8000){
        r=sa-sb;if(!r)return 0; /* signed cancellation depends on rounding */
        if(!(r>>32)){r<<=32;e-=32;}
        if(e<=0)return 0;
        d=__builtin_clz((unsigned int)(r>>32));r<<=d;e-=d;
        if(e<=0)return 0;
    }else{
        r=sa+sb;
        if(r<sa){if((r&1)||++e>=0x7fff)return 0;r=(r>>1)|0x8000000000000000ULL;}
    }
    if(!m_exact_precision(r))return 0;
    z->signif=r;z->signExp=(unsigned short)(e|(a->signExp&0x8000));return 1;
}
static __inline__ int m_widen64(unsigned long long u,extFloat80_t *v)
{
    unsigned int e=(unsigned int)(u>>52)&0x7ff;
    unsigned long long frac=u&0xfffffffffffffULL;
    if(e==0x7ff||(!e&&frac))return 0;
    v->signExp=(unsigned short)((u>>48)&0x8000);
    if(e){v->signExp|=e+15360;v->signif=(frac|0x10000000000000ULL)<<11;}
    else v->signif=0;
    return 1;
}
static __inline__ int m_widen32(unsigned int u,extFloat80_t *v)
{
    unsigned int e=(u>>23)&255,frac=u&0x7fffff;
    if(e==255||(!e&&frac))return 0;
    v->signExp=(unsigned short)((u>>16)&0x8000);
    if(e){v->signExp|=e+16256;v->signif=(unsigned long long)(frac|0x800000U)<<40;}
    else v->signif=0;
    return 1;
}
/* Integer-only exact conversions. FILD ignores precision control; FIST's
 * exact path accepts only representable integral values, with no sticky flags. */
static __inline__ void m_from_int(long long v,extFloat80_t *z)
{
    unsigned long long x=(unsigned long long)v;
    unsigned int hi,lo,bit;
    z->signExp=v<0?0x8000:0;
    if(v<0)x=0-x;
    if(!x){z->signif=0;return;}
    hi=(unsigned int)(x>>32);lo=(unsigned int)x;
    bit=hi?63U-__builtin_clz(hi):31U-__builtin_clz(lo);
    z->signExp|=0x3fffU+bit;z->signif=x<<(63-bit);
}
static __inline__ int m_to_int_exact(const extFloat80_t *a,int bits,long long *out)
{
    unsigned int e=a->signExp&0x7fffU,neg=a->signExp>>15,shift;
    unsigned long long x,limit;
    if(!e&&!a->signif){*out=0;return 1;}
    if(e<0x3fff||e>0x403e||!(a->signif>>63))return 0;
    shift=0x403e - e;x=a->signif>>shift;
    if((x<<shift)!=a->signif)return 0;
    limit=1ULL<<(bits-1);if(x>limit||(x==limit&&!neg))return 0;
    *out=(long long)(neg?0-x:x);return 1;
}
/* Exact normal (and signed-zero) stores; subnormal and rounded stores
 * retain the SoftFloat path and its flags. */
static __inline__ int m_narrow_exact(const extFloat80_t *a,int n,unsigned long long *out)
{
    unsigned int e=a->signExp&0x7fffU;unsigned long long sign=(unsigned long long)(a->signExp>>15);
    if(!e&&!a->signif){*out=sign<<(n==4?31:63);return 1;}
    if(!(a->signif>>63))return 0;
    if(n==4){if(e<=16256||e>=16511||(a->signif&0xffffffffffULL))return 0;
        *out=(sign<<31)|((e-16256U)<<23)|((a->signif>>40)&0x7fffffU);}
    else {if(e<=15360||e>=17407||(a->signif&0x7ffULL))return 0;
        *out=(sign<<63)|((unsigned long long)(e-15360U)<<52)|((a->signif>>11)&0xfffffffffffffULL);}
    return 1;
}
static void m_calc(int op,const extFloat80_t *a,const extFloat80_t *b,extFloat80_t *z)
{
    switch(op){
    case 0: extF80M_add(a,b,z); break;
    case 1: extF80M_mul(a,b,z); break;
    case 4: extF80M_sub(a,b,z); break;
    case 5: extF80M_sub(b,a,z); break;
    case 6: extF80M_div(a,b,z); break;
    case 7: extF80M_div(b,a,z); break;
    }
}
/* Compare magnitudes against a separately truncated result, without changing
 * the operation's exception flags. No second computation on the exact path. */
static void m_round_c1(struct math387_state *s,const extFloat80_t *z,const extFloat80_t *t)
{
    unsigned int e=z->signExp&0x7fff,te=t->signExp&0x7fff;
    s->sw&=~M_C1;
    if(e>te||(e==te&&z->signif>t->signif))s->sw|=M_C1;
}
static int m_arith(struct math387_state *s,int op,const extFloat80_t *a,const extFloat80_t *b,extFloat80_t *z)
{
    unsigned int f,rc;
    extFloat80_t aa,bb,t;
    int shift,ea,eb,sa,sb;
#ifndef CONFIG_MATH_NO_FAST_ARITH
    if(m_fast_arith(op,a,b,z))return 0;
#endif
    if(op<0||op>7||op==2||op==3)return -1;
    /* NaN and unsupported operands have priority over denormal operands.
     * The x87 selects a quiet NaN over a signaling NaN, then the larger
     * significand (positive sign on a tie). Preserve payload and sign. */
    {int ac=m_class(a),bc=m_class(b);const extFloat80_t *pick;
     if(ac>=4||bc>=4){
        if(ac==5||bc==5)s->sw|=1;
        if((ac==5&&((a->signExp&0x7fff)!=0x7fff||!(a->signif>>63)))||
           (bc==5&&((b->signExp&0x7fff)!=0x7fff||!(b->signif>>63)))){m_indefinite(z);return 0;}
        if(ac<4)pick=b;else if(bc<4)pick=a;
        else if(ac!=bc)pick=ac==4?a:b;
        else if(a->signif!=b->signif)pick=a->signif>b->signif?a:b;
        else pick=a->signExp<b->signExp?a:b;
        *z=*pick;z->signif|=0x4000000000000000ULL;return 0;
     }}
    /* Division by zero precedes a denormal numerator on x87. */
    if(!((op==6&&m_class(b)==0)||(op==7&&m_class(a)==0))){m_denormal(s,a);m_denormal(s,b);}
    m_calc(op,a,b,z); f=softfloat_exceptionFlags;
    /* For supported normal operands, exponent translation commutes with
     * rounding. Recompute a wrapped result only when a representable scaling
     * of the original operands exists. Otherwise fail closed. */
    if((f&softfloat_flag_overflow)&&!(s->cw&8))shift=-24576;
    else if(!(s->cw&16)&&((f&softfloat_flag_underflow)||
        ((op==1||op==6||op==7)&&m_normal(a)&&m_normal(b)&&!(z->signExp&0x7fff))))shift=24576;
    else shift=0;
    aa=*a;bb=*b;
    if(shift){
        if(!m_normal(a)||!m_normal(b))return -1;
        ea=a->signExp&0x7fff;eb=b->signExp&0x7fff;
        if(op==0||op==4||op==5){
            if(ea+shift<1||ea+shift>32766||eb+shift<1||eb+shift>32766)return -1;
            aa.signExp=(a->signExp&0x8000)|(ea+shift);bb.signExp=(b->signExp&0x8000)|(eb+shift);
        }else{
        sa=op==7?-1:1;sb=op==6?-1:1;
        /* Choose valid exponent shifts whose signed sum is the target. */
        {int low=1-ea,high=32766-ea,l2=1-eb,h2=32766-eb,x,y;
         if(sa<0){x=low;low=-high;high=-x;}if(sb<0){x=l2;l2=-h2;h2=-x;}
         x=shift-h2;if(x<low)x=low;y=shift-x;
         if(x>high||y<l2||y>h2)return -1;
         aa.signExp=(a->signExp&0x8000)|(ea+sa*x);
         bb.signExp=(b->signExp&0x8000)|(eb+sb*y);}}
        softfloat_exceptionFlags=0;m_calc(op,&aa,&bb,z);
        if(!m_normal(z)||(softfloat_exceptionFlags&~softfloat_flag_inexact))return -1;
        f=(shift<0?softfloat_flag_overflow:softfloat_flag_underflow)|softfloat_exceptionFlags;
    }
    if((f&softfloat_flag_inexact)&&!(f&(softfloat_flag_invalid|softfloat_flag_infinite))){
        rc=softfloat_roundingMode;softfloat_roundingMode=softfloat_round_minMag;softfloat_exceptionFlags=0;
        m_calc(op,&aa,&bb,&t);m_round_c1(s,z,&t);softfloat_roundingMode=rc;
    }
    softfloat_exceptionFlags=f;
    return 0;
}
#ifdef CONFIG_MATH_TRANSCENDENTAL
/* Experimental finite-domain transcendental approximation using binary128
 * SoftFloat intermediates. NOT a bit-exact reproduction of the 387 ROM.
 * Opt-in because the existing interrupt exclusion spans these computations.
 * All arithmetic remains integer-only in the kernel. */
static float128_t q_const(unsigned long long hi,unsigned long long lo)
{float128_t r;r.v[0]=lo;r.v[1]=hi;return r;}
static float128_t q_int(int n){float128_t r;i32_to_f128M(n,&r);return r;}
static float128_t q_neg(float128_t a){a.v[1]^=0x8000000000000000ULL;return a;}
static float128_t q_abs(float128_t a){a.v[1]&=0x7fffffffffffffffULL;return a;}
static int q_exp(float128_t a){return (int)((a.v[1]>>48)&0x7fff);}
static int q_zero(float128_t a){return !(a.v[1]&0x7fffffffffffffffULL)&&!a.v[0];}
static float128_t q_add(float128_t a,float128_t b){float128_t r;f128M_add(&a,&b,&r);return r;}
static float128_t q_sub(float128_t a,float128_t b){float128_t r;f128M_sub(&a,&b,&r);return r;}
static float128_t q_mul(float128_t a,float128_t b){float128_t r;f128M_mul(&a,&b,&r);return r;}
static float128_t q_div(float128_t a,float128_t b){float128_t r;f128M_div(&a,&b,&r);return r;}
static int q_lt(float128_t a,float128_t b){return f128M_lt(&a,&b);}
static int q_small(float128_t term,float128_t sum)
{return q_zero(term)||(!q_zero(sum)&&q_exp(term)<q_exp(sum)-118);}
static float128_t q_ln2(void){return q_const(0x3ffe62e42fefa39eULL,0xf35793c7673007e6ULL);}
static float128_t q_pi(void){return q_const(0x4000921fb54442d1ULL,0x8469898cc51701b8ULL);}
static float128_t q_halfpi(void){return q_const(0x3fff921fb54442d1ULL,0x8469898cc51701b8ULL);}
static float128_t q_quarterpi(void){return q_const(0x3ffe921fb54442d1ULL,0x8469898cc51701b8ULL);}
static int q_input(const extFloat80_t *a,float128_t *q)
{
    int e=a->signExp&0x7fff;
    if(!a->signif&&!e){extF80M_to_f128M(a,q);return 0;}
    if(e<0x3fff-1000||e>0x3fff+1000||!(a->signif>>63))return -1;
    extF80M_to_f128M(a,q);return 0;
}
static int q_sincos(float128_t x,float128_t *sn,float128_t *cs)
{
    float128_t h=q_halfpi(),z,z2,ts,tc,ss,cc,kq,one=q_int(1);
    long long k;int i;
    if(q_zero(x)){*sn=x;*cs=one;return 0;}
    if(q_exp(x)>=0x3fff+63)return -1;
    z=q_div(x,h);k=f128M_to_i64(&z,softfloat_round_near_even,0);i64_to_f128M(k,&kq);
    /* Split pi/2 into exact binary128 terms. The first two terms
     * have 48 significant bits, so multiplication by k < 2^63 is
     * exact. Avoid catastrophic cancellation at large arguments. */
    z=q_sub(x,q_mul(kq,q_const(0x3fff921fb54442d0ULL,0)));
    z=q_sub(z,q_mul(kq,q_const(0x3fcf8469898cc516ULL,0)));
    z=q_sub(z,q_mul(kq,q_const(0x3f9f01b839a25204ULL,0x9c1114cf98e80000ULL)));
    z2=q_neg(q_mul(z,z));ts=ss=z;tc=cc=one;
    for(i=1;i<=28;i++){
        ts=q_div(q_mul(ts,z2),q_int((2*i)*(2*i+1)));ss=q_add(ss,ts);
        tc=q_div(q_mul(tc,z2),q_int((2*i-1)*(2*i)));cc=q_add(cc,tc);
        if(q_small(ts,ss)&&q_small(tc,cc))break;
    }
    switch((unsigned int)k&3){case 0:*sn=ss;*cs=cc;break;case 1:*sn=cc;*cs=q_neg(ss);break;case 2:*sn=q_neg(ss);*cs=q_neg(cc);break;default:*sn=q_neg(cc);*cs=ss;}
    return 0;
}
static float128_t q_atan_small(float128_t x)
{
    float128_t xx=q_neg(q_mul(x,x)),t=x,sum=x,part;int i;
    for(i=1;i<=64;i++){t=q_mul(t,xx);part=q_div(t,q_int(2*i+1));sum=q_add(sum,part);if(q_small(part,sum))break;}
    return sum;
}
static float128_t q_atan_unit(float128_t x)
{
    float128_t threshold=q_const(0x3ffda827999fcef3ULL,0x2422cbec4d9baa56ULL),one=q_int(1);
    if(q_lt(threshold,x))return q_add(q_quarterpi(),q_atan_small(q_div(q_sub(x,one),q_add(x,one))));
    return q_atan_small(x);
}
static float128_t q_atan2(float128_t y,float128_t x)
{
    int sy=(int)(y.v[1]>>63),sx=(int)(x.v[1]>>63);float128_t a,b,r;
    a=q_abs(y);b=q_abs(x);
    if(q_zero(a))r=q_int(0);
    else if(q_zero(b))r=q_halfpi();
    else if(q_lt(b,a))r=q_sub(q_halfpi(),q_atan_unit(q_div(b,a)));
    else r=q_atan_unit(q_div(a,b));
    if(sx)r=q_sub(q_pi(),r);
    return sy?q_neg(r):r;
}
static float128_t q_log_series(float128_t t)
{
    float128_t tt=q_mul(t,t),term=t,sum=t,p;int i;
    for(i=1;i<=64;i++){term=q_mul(term,tt);p=q_div(term,q_int(2*i+1));sum=q_add(sum,p);if(q_small(p,sum))break;}
    return q_mul(q_int(2),sum);
}
static int q_log2(float128_t x,float128_t *out)
{
    int e=q_exp(x);float128_t one=q_int(1),t;
    if((x.v[1]>>63)||!e||e==0x7fff)return -1;
    x.v[1]=(x.v[1]&0x0000ffffffffffffULL)|0x3fff000000000000ULL;
    t=q_div(q_sub(x,one),q_add(x,one));
    *out=q_add(q_int(e-0x3fff),q_div(q_log_series(t),q_ln2()));return 0;
}
static float128_t q_exp2m1(float128_t x)
{
    float128_t z=q_mul(x,q_ln2()),t=z,sum=z;int i;
    for(i=2;i<=48;i++){t=q_div(q_mul(t,z),q_int(i));sum=q_add(sum,t);if(q_small(t,sum))break;}
    return sum;
}
static int m_trans(struct math387_state *s,int op)
{
    extFloat80_t a,b,z,other;float128_t x,y,r,ss,cc,one=q_int(1),half=q_const(0x3ffe000000000000ULL,0);
    unsigned int round=softfloat_roundingMode;
    int pop=0,push=0,ac,bc,as,bs,force_inexact=0;
    if(m_get(s,0,&a))return 0;
    if(op==0xf1||op==0xf3||op==0xf9){
        if(m_get(s,1,&b))return 0;
        ac=m_class(&a);bc=m_class(&b);as=a.signExp>>15;bs=b.signExp>>15;
        if(ac>=4||bc>=4){if(m_arith(s,0,&a,&b,&z))return 0;goto binary_result;}
        if(ac==2||bc==2)s->sw|=2;
        if(op==0xf3){ /* atan2(y,x): signed axes and infinities. */
            if((bc==0&&!as)||(ac==3&&!as&&bc!=3)){
                z.signif=0;z.signExp=bs?0x8000:0;goto binary_result;
            }
            softfloat_roundingMode=softfloat_round_near_even;
            if(bc==0||(ac==3&&bc!=3)){r=q_pi();}
            else if(ac==3&&bc==3){r=q_quarterpi();if(as)r=q_sub(q_pi(),r);}
            else if(ac==0||bc==3){r=q_halfpi();}
            else goto trans_finite;
            if(bs)r=q_neg(r);pop=1;force_inexact=1;goto trans_round;
        }else{ /* y*log2(x) / y*log2(1+x) special domains. */
            int minus_one=as&&a.signExp==0xbfff&&a.signif==0x8000000000000000ULL;
            int log_zero=(op==0xf1&&a.signExp==0x3fff&&a.signif==0x8000000000000000ULL)||(op==0xf9&&ac==0);
            if((op==0xf1&&as&&ac!=0)||(op==0xf9&&as&&ac!=0&&!minus_one&&(ac==3||(a.signExp&0x7fff)>=0x3fff))){s->sw|=1;m_indefinite(&z);goto binary_result;}
            if((op==0xf1&&ac==0)||(op==0xf9&&minus_one)){
                if(bc==0){s->sw|=1;m_indefinite(&z);}else {if(bc!=3)s->sw|=4;z.signif=0x8000000000000000ULL;z.signExp=bs?0x7fff:0xffff;}
                goto binary_result;
            }
            if(log_zero){if(bc==3){s->sw|=1;m_indefinite(&z);}else{z.signif=0;z.signExp=(bs^(op==0xf9&&as))?0x8000:0;}goto binary_result;}
            if(ac==3){if(bc==0){s->sw|=1;m_indefinite(&z);}else{z.signif=0x8000000000000000ULL;z.signExp=bs?0xffff:0x7fff;}goto binary_result;}
            if(bc==0||bc==3){int negative=op==0xf9?as:(a.signExp&0x7fff)<0x3fff;
                z.signif=bc==3?0x8000000000000000ULL:0;z.signExp=(bc==3?0x7fff:0)|((bs^negative)?0x8000:0);goto binary_result;}
        }
    }
trans_finite:
    /* Exact special-operand semantics for the five unary transcendental
     * opcodes. A two-result NaN operation pushes a second copy, not 1.0.
     * m_update_pending/commit handles an unmasked invalid exception. */
    if(op==0xf0||op==0xf2||op==0xfb||op==0xfe||op==0xff){
        int cl=m_class(&a);int dual=op==0xf2||op==0xfb;
        if(cl>=4||cl==3){
            z=a;
            if(cl==3){
                if(op==0xf0){if(a.signExp&0x8000){z.signif=0x8000000000000000ULL;z.signExp=0xbfff;}}
                else{s->sw|=1;m_indefinite(&z);}
            }else if(cl==5){s->sw|=1;if((a.signExp&0x7fff)==0x7fff&&(a.signif>>63))z.signif|=0x4000000000000000ULL;else m_indefinite(&z);}
            s->sw&=~M_C2;m_set(s,0,&z);if(dual)return m_push(s,&z)==0;return 1;
        }
        if(cl==0){
            s->sw&=~M_C2;z.signif=0x8000000000000000ULL;z.signExp=0x3fff;
            if(op==0xff)m_set(s,0,&z);
            if(dual)return m_push(s,&z)==0;return 1;
        }
    }
    /* x87 defines C2 and leaves the stack alone for |x| >= 2^63 on trig. */
    if(op==0xf2||op==0xfb||op==0xfe||op==0xff){
        int e=a.signExp&0x7fff;
        if(e>=0x3fff+63&&e<0x7fff&&(a.signif>>63)){s->sw|=M_C2;return 1;}
    }
    if(q_input(&a,&x))return 0;
    softfloat_roundingMode=softfloat_round_near_even;
    switch(op){
        case 0xf0: /* F2XM1 */
            if(q_lt(one,q_abs(x)))goto reject;
            r=q_zero(x)?x:q_exp2m1(x);break;
        case 0xf1: case 0xf9: /* FYL2X / FYL2XP1 */
            if(m_get(s,1,&b)||q_input(&b,&y))goto reject;
            if(op==0xf1){if(q_log2(x,&r))goto reject;}
            else if(!q_lt(half,q_abs(x))){r=q_div(q_log_series(q_div(x,q_add(q_int(2),x))),q_ln2());}
            else {if(q_log2(q_add(one,x),&r))goto reject;}
            r=q_mul(y,r);pop=1;break;
        case 0xf3: /* FPATAN */
            if(m_get(s,1,&b)||q_input(&b,&y))goto reject;
            r=q_atan2(y,x);pop=1;break;
        case 0xf2:case 0xfb:case 0xfe:case 0xff: /* FPTAN / FSINCOS / FSIN / FCOS */
            if(q_sincos(x,&ss,&cc))goto reject;
            s->sw&=~M_C2;
            if(op==0xf2){r=q_div(ss,cc);cc=one;push=1;}
            else if(op==0xfb){r=ss;push=1;}
            else r=op==0xfe?ss:cc;
            break;
        default:goto reject;
    }
    /* Internal quad series flags are not architectural x87 flags. Round
     * the final value once, with RC; nontrivial finite transcendentals set
     * PE as on native x87. C1 is based on the final rounded magnitude. */
    force_inexact=!q_zero(r)||((op==0xfb||op==0xff)&&!q_zero(x));
trans_round:
    {extFloat80_t truncated;unsigned int f;
     softfloat_exceptionFlags=0;softfloat_roundingMode=round;
     f128M_to_extF80M(&r,&z);f=softfloat_exceptionFlags;
     if(force_inexact)f|=softfloat_flag_inexact;
     softfloat_roundingMode=softfloat_round_minMag;softfloat_exceptionFlags=0;
     f128M_to_extF80M(&r,&truncated);m_round_c1(s,&z,&truncated);
     softfloat_roundingMode=round;softfloat_exceptionFlags=f;
     if(push){unsigned int primary_c1=s->sw&M_C1;
        f128M_to_extF80M(&cc,&other);f=softfloat_exceptionFlags;
        if(op==0xfb){softfloat_roundingMode=softfloat_round_minMag;softfloat_exceptionFlags=0;
            f128M_to_extF80M(&cc,&truncated);m_round_c1(s,&other,&truncated);
            s->sw|=primary_c1;softfloat_roundingMode=round;softfloat_exceptionFlags=f;}
     }}
    if(pop)goto binary_result;
    m_set(s,0,&z);
    if(push)return m_push(s,&other)==0;
    return 1;
binary_result:
    m_set(s,1,&z);return m_pop(s)==0;
reject:
    softfloat_roundingMode=round;return 0;
}
#endif /* CONFIG_MATH_TRANSCENDENTAL */
/* Packed 18-digit decimal (FBLD/FBSTP). Reject invalid digits and out-of-range
 * conversions rather than write an invented indefinite BCD value. */
static int m_bcd_load(const unsigned char *p,extFloat80_t *v)
{
    unsigned long long n=0;int i,lo,hi;
    for(i=8;i>=0;i--){lo=p[i]&15;hi=p[i]>>4;if(lo>9||hi>9)return -1;n=n*100+hi*10+lo;}
    i64_to_extF80M((long long)n,v);if(p[9]&0x80)v->signExp|=0x8000;return 0;
}
static int m_bcd_store(struct math387_state *s,const extFloat80_t *v,unsigned char *p)
{
    long long i=extF80M_to_i64(v,softfloat_roundingMode,1);unsigned long long n;
    int j;unsigned int lo,hi;
    if((softfloat_exceptionFlags&softfloat_flag_invalid)||i>999999999999999999LL||i< -999999999999999999LL){
        softfloat_exceptionFlags=(softfloat_exceptionFlags&~softfloat_flag_inexact)|softfloat_flag_invalid;
        for(j=0;j<7;j++)p[j]=0;p[7]=0xc0;p[8]=p[9]=0xff;return 0;
    }
    if(softfloat_exceptionFlags&softfloat_flag_inexact){
        unsigned int f=softfloat_exceptionFlags;
        long long t=extF80M_to_i64(v,softfloat_round_minMag,0);
        if(t!=i)s->sw|=M_C1;
        softfloat_exceptionFlags=f;
    }
    n=(unsigned long long)(i<0?-i:i);
    for(j=0;j<9;j++){lo=(unsigned int)(n%10);n/=10;hi=(unsigned int)(n%10);n/=10;p[j]=(unsigned char)((hi<<4)|lo);}
    p[9]=(v->signExp&0x8000)?0x80:0;return 0;
}
static int m_addr16(struct decoder *d,int m,unsigned int *addr)
{
    unsigned int a=0;int mod=m>>6,r=m&7,x,y;
    switch(r){case 0:a=reg32(d->sc,3)+reg32(d->sc,6);break;case 1:a=reg32(d->sc,3)+reg32(d->sc,7);break;
    case 2:a=reg32(d->sc,5)+reg32(d->sc,6);break;case 3:a=reg32(d->sc,5)+reg32(d->sc,7);break;
    case 4:a=reg32(d->sc,6);break;case 5:a=reg32(d->sc,7);break;case 6:a=mod?reg32(d->sc,5):0;break;default:a=reg32(d->sc,3);}
    if(mod==1){x=fetch(d);if(x<0)return -1;a+=(unsigned int)(signed char)x;}
    else if(mod==2||(mod==0&&r==6)){x=fetch(d);y=fetch(d);if(x<0||y<0)return -1;a+=(unsigned int)(x|(y<<8));}
    *addr=a&0xffff;return 0;
}
/* Same-page two-byte instruction fast path. No page-in speculation and no
 * stale validation across interrupts; fall back for prefixes/page crossings. */
static int m_fetch_pair(struct decoder *d,int *op,int *modrm)
{
    unsigned int a=d->sc->eip,flags;unsigned short pair;
    if(a>=PAGE_OFFSET-1||(a&PAGE_MASK)!=((a+1)&PAGE_MASK))return 0;
    SAVE_FLAGS(flags);CLI();
    if(!compat386_user_page_ready(a,0)){RESTORE_FLAGS(flags);return 0;}
    __builtin_memcpy(&pair,(const void *)a,2);
    RESTORE_FLAGS(flags);
    *op=pair&255;d->len=1;
    if(*op<0xd8||*op>0xdf)return 2;
    *modrm=pair>>8;d->len=2;return 1;
}
/* Decode a single #NM. Return 1=completed, 0=unsupported, -1=bad memory.
 * All state changes are staged, so unsupported instructions never advance EIP.
 */
static int math387_one(struct sigcontext *sc,int nofault)
{
    struct decoder d;
    struct math387_state s;
    extFloat80_t a,b,z;
    float32_t f32; float64_t f64;
    unsigned char buf[108];
    unsigned int addr=0,flags;
    unsigned long long u;
    int op,m,k,i,n=0,w=0,kind=0,ok=0,dst=0,pop=0,ax=0,word=0,env=0,control=0,address16=0,override=0,nowait=0;
    unsigned int pending;
    unsigned int segment=0;
    enum {F32=1,F64,I16,I32,I64,F80,CW,SW,ENV,SAVE,BCD};
    if((sc->cs&0xffffU)!=(USER_CS|USER_PL) ||
       (sc->eflags&(0x20000U|0x100U))) return 0;
    d.sc=sc; d.len=0; d.nofault=nofault;
    i=m_fetch_pair(&d,&op,&m);
    if(i==1)goto decoded;
    if(!i){op=fetch(&d); if(op<0) return -1;}
    for(;;){
        if(op==0x66)word=1;
        else if(op==0x67)address16=1;
        else if(op==0x26||op==0x2e||op==0x36||op==0x3e||op==0x64||op==0x65)override=op;
        else break;
        op=fetch(&d);if(op<0)return -1;
    }
    if(op==0x9b){if(current->math387.initialized&&(current->math387.sw&0x80))return -2;sc->eip+=d.len;return 1;}
    if(op<0xd8||op>0xdf) return 0;
    m=fetch(&d); if(m<0) return -1;
 decoded:
    k=(m>>3)&7; i=m&7;
    if(m<0xc0){
        switch(override){case 0x26:segment=sc->es;break;case 0x2e:segment=sc->cs;break;
        case 0x36:segment=sc->oldss;break;case 0x3e:segment=sc->ds;break;
        case 0x64:segment=sc->fs;break;case 0x65:segment=sc->gs;break;
        default:
            if((sc->ds&0xffffU)!=(USER_DS|USER_PL)||(sc->oldss&0xffffU)!=(USER_DS|USER_PL))return 0;
            segment=sc->ds;
        }
        segment&=0xffffU;
        if(segment!=(USER_DS|USER_PL)&&segment!=(USER_CS|USER_PL))return 0;
        if(address16?m_addr16(&d,m,&addr):effective_address(&d,m,&addr))return -1;
        switch(op){
        case 0xd8:kind=F32;n=4;break;
        case 0xdc:kind=F64;n=8;break;
        case 0xda:kind=I32;n=4;break;
        case 0xde:kind=I16;n=2;break;
        case 0xd9:
            if(k==0||k==2||k==3){kind=F32;n=4;w=k!=0;}
            else if(k==4||k==6){kind=ENV;n=word?14:28;w=k==6;}
            else if(k==5||k==7){kind=CW;n=2;w=k==7;}
            break;
        case 0xdd:
            if(k==0||k==2||k==3){kind=F64;n=8;w=k!=0;}
            else if(k==4||k==6){kind=SAVE;n=word?94:108;w=k==6;}
            else if(k==7){kind=SW;n=2;w=1;}
            break;
        case 0xdb:
            if(k==0||k==2||k==3){kind=I32;n=4;w=k!=0;}
            else if(k==5||k==7){kind=F80;n=10;w=k==7;}
            break;
        case 0xdf:
            if(k==0||k==2||k==3){kind=I16;n=2;w=k!=0;}
            else if(k==4||k==6){kind=BCD;n=10;w=k==6;}
            else if(k==5||k==7){kind=I64;n=8;w=k==7;}
            break;
        }
        if(!kind||(w&&segment!=(USER_DS|USER_PL))) return 0;
        if(addr>=PAGE_OFFSET || (unsigned int)n>PAGE_OFFSET-addr) return -1;
    }
    nowait=(op==0xdb&&(m>=0xe0&&m<=0xe4))||(op==0xdf&&m==0xe0)||
        (w&&(kind==CW||kind==SW||kind==ENV||kind==SAVE));
    if(current->math387.initialized&&(current->math387.sw&0x80)&&!nowait)return -2;
    SAVE_FLAGS(flags); CLI();
    if(n&&!m_ready(addr,n,w)){
        RESTORE_FLAGS(flags);
        if(nofault||m_prepare(addr,n,w,sc,0))return -1;
        SAVE_FLAGS(flags);CLI();
        if(!m_ready(addr,n,w)){RESTORE_FLAGS(flags);return -1;}
    }
    s=current->math387;
    if(!s.initialized)m_init(&s);
    m_sf_begin(&s);
    control=(kind==CW||kind==SW||kind==ENV||kind==SAVE||
        (op==0xdb&&(m>=0xe0&&m<=0xe4))||(op==0xdf&&m==0xe0));
    if(!control){
        if(!(op==0xd9&&(m==0xf5||m==0xf8)))s.sw&=~M_C1;
        s.ip=sc->eip;s.cs=(unsigned short)sc->cs;s.fop=((op&7)<<8)|m;
        if(n){s.dp=addr;s.ds=(unsigned short)segment;}
    }
    if(n){
        if(kind==ENV||kind==SAVE){
            env=word?14:28;
            if(w){
                m_env_store(&s,buf,word);
                if(kind==SAVE){m_registers_store(&s,buf+env);m_init(&s);}
                else s.cw|=0x3f;
            }else{
                m_copy(buf,(const unsigned char *)addr,n);
                if(m_env_load(&s,buf,word))goto done;
                if(kind==SAVE)m_registers_load(&s,buf+env);
            }
            ok=1;goto done;
        }
        if(!w){
            m_copy(buf,(const unsigned char *)addr,n);
            u=m_load(buf,n>8?8:n);
            switch(kind){
            case F32:f32.v=(unsigned int)u;if(!(f32.v&0x7f800000U)&&(f32.v&0x7fffffU))s.sw|=2;if(!m_widen32(f32.v,&b))f32_to_extF80M(f32,&b);break;
            case F64:f64.v=u;if(!(u&0x7ff0000000000000ULL)&&(u&0xfffffffffffffULL))s.sw|=2;if(!m_widen64(u,&b))f64_to_extF80M(f64,&b);break;
            case I16:m_from_int((short)u,&b);break;
            case I32:m_from_int((int)u,&b);break;
            case I64:m_from_int((long long)u,&b);break;
            case BCD:if(m_bcd_load(buf,&b)){s.sw|=1;if(!(s.cw&1))goto done;m_indefinite(&b);}break;
            case F80:b.signif=u;b.signExp=(unsigned short)m_load(buf+8,2);break;
            case CW:
                if((u&0x300)==0x100)goto done;
                s.cw=(unsigned short)u;ok=1;goto done;
            }
            if(op==0xd8||op==0xdc||op==0xda||op==0xde){
                if(m_get(&s,0,&a))goto done;
                if(k==2||k==3){if(m_compare(&s,&a,&b,0))goto done;if(k==3&&m_pop(&s))goto done;}
                else {if(m_arith(&s,k,&a,&b,&z))goto done;m_set(&s,0,&z);}
            }else if(m_push(&s,&b))goto done;
        }else{
            if(kind==CW)u=s.cw;
            else if(kind==SW)u=m_status(&s);
            else {
                if(m_get(&s,0,&a))goto done;
                switch(kind){
                case F32:if(m_narrow_exact(&a,4,&u))break;f32=extF80M_to_f32(&a);u=f32.v;
                    if(softfloat_exceptionFlags&softfloat_flag_inexact){unsigned int f=softfloat_exceptionFlags,rc=softfloat_roundingMode;softfloat_roundingMode=softfloat_round_minMag;softfloat_exceptionFlags=0;f32=extF80M_to_f32(&a);if((u&0x7fffffffU)>(f32.v&0x7fffffffU))s.sw|=M_C1;softfloat_roundingMode=rc;softfloat_exceptionFlags=f;}break;
                case F64:if(m_narrow_exact(&a,8,&u))break;f64=extF80M_to_f64(&a);u=f64.v;
                    if(softfloat_exceptionFlags&softfloat_flag_inexact){unsigned int f=softfloat_exceptionFlags,rc=softfloat_roundingMode;softfloat_roundingMode=softfloat_round_minMag;softfloat_exceptionFlags=0;f64=extF80M_to_f64(&a);if((u&0x7fffffffffffffffULL)>(f64.v&0x7fffffffffffffffULL))s.sw|=M_C1;softfloat_roundingMode=rc;softfloat_exceptionFlags=f;}break;
                case I16:case I32:case I64:{
                    long long v;
                    if(m_to_int_exact(&a,kind==I16?16:kind==I32?32:64,&v)){u=(unsigned long long)v;break;}
                    v=extF80M_to_i64(&a,softfloat_roundingMode,1);
                    if((softfloat_exceptionFlags&softfloat_flag_invalid)||(kind==I16&&(v<-32768||v>32767))||(kind==I32&&(v<(-2147483647LL-1)||v>2147483647LL))){
                        softfloat_exceptionFlags=(softfloat_exceptionFlags&~softfloat_flag_inexact)|softfloat_flag_invalid;
                        u=kind==I16?0x8000ULL:(kind==I32?0x80000000ULL:0x8000000000000000ULL);
                    }else {u=(unsigned long long)v;if(softfloat_exceptionFlags&softfloat_flag_inexact){unsigned int f=softfloat_exceptionFlags;long long t=extF80M_to_i64(&a,softfloat_round_minMag,0);if(v!=t)s.sw|=M_C1;softfloat_exceptionFlags=f;}}break;}
                case BCD:if(m_bcd_store(&s,&a,buf))goto done;if(m_pop(&s))goto done;ok=1;goto done;
                case F80:u=a.signif;m_store(buf+8,2,a.signExp);break;
                default:goto done;
                }
                if((k==3||k==7)&&m_pop(&s))goto done;
            }
            m_store(buf,n>8?8:n,u);
        }
        ok=1;goto done;
    }
    /* Register forms, including the arithmetic direction of DC/DE. */
    if(op==0xd9){
        if(m>=0xc0&&m<=0xc7){if(!m_get(&s,i,&a)&&!m_push(&s,&a))ok=1;}
        else if(m>=0xc8&&m<=0xcf){if(!m_get(&s,0,&a)&&!m_get(&s,i,&b)){m_set(&s,0,&b);m_set(&s,i,&a);ok=1;}}
        else if(m>=0xe8&&m<=0xee){if(!m_constant(&s,m,&a)&&!m_push(&s,&a))ok=1;}
        else if(m==0xe0||m==0xe1){if(!m_get(&s,0,&a)){a.signExp=m==0xe0?a.signExp^0x8000:a.signExp&0x7fff;m_set(&s,0,&a);ok=1;}}
        else if(m==0xe5){unsigned int e;s.sw&=~M_CC;if(m_get_raw(&s,0,&a))s.sw|=M_C3|M_C0;else{e=a.signExp&0x7fff;if(a.signExp&0x8000)s.sw|=M_C1;if(!e&&!a.signif)s.sw|=M_C3;else if(!e)s.sw|=M_C3|M_C2;else if(e==0x7fff)s.sw|=(a.signif==0x8000000000000000ULL?M_C0|M_C2:M_C0);else if(a.signif>>63)s.sw|=M_C2;}ok=1;}
        else if(m==0xe4){ /* FTST */
            if(!m_get(&s,0,&a)){b.signif=0;b.signExp=0;if(!m_compare(&s,&a,&b,0))ok=1;}
        }
        else if(m==0xfa){ /* FSQRT */
            if(!m_get(&s,0,&a)){m_denormal(&s,&a);extF80M_sqrt(&a,&z);
                if(softfloat_exceptionFlags&softfloat_flag_inexact){extFloat80_t t;unsigned int f=softfloat_exceptionFlags,rc=softfloat_roundingMode;softfloat_roundingMode=softfloat_round_minMag;softfloat_exceptionFlags=0;extF80M_sqrt(&a,&t);m_round_c1(&s,&z,&t);softfloat_roundingMode=rc;softfloat_exceptionFlags=f;}
                m_set(&s,0,&z);ok=1;}
        }
        else if(m==0xf5||m==0xf8){ /* FPREM1 / FPREM */
            if(!m_get(&s,0,&a)&&!m_get(&s,1,&b)&&!m_remainder(&s,m==0xf5,&a,&b)){m_set(&s,0,&a);ok=1;}
        }
        else if(m==0xfc){ /* FRNDINT, RC from control word */
            if(!m_get(&s,0,&a)){int cl=m_class(&a);m_denormal(&s,&a);extF80M_roundToInt(&a,softfloat_roundingMode,1,&z);
                if((cl==1||cl==2)&&(a.signif!=z.signif||a.signExp!=z.signExp)){
                    softfloat_exceptionFlags|=softfloat_flag_inexact;m_round_c1(&s,&z,&a);
                }
                m_set(&s,0,&z);ok=1;}
        }
        else if(m==0xfd){ /* FSCALE: full precision, independent of PC. */
            long long scale;int exponent,ac,bc;unsigned int precision;
            if(m_get(&s,0,&a)||m_get(&s,1,&b))goto done;
            ac=m_class(&a);bc=m_class(&b);
            if(ac>=4||bc>=4){extF80M_add(&a,&b,&z);m_set(&s,0,&z);ok=1;goto done;}
            if(ac==2||bc==2)s.sw|=2;
            if(bc==3){
                if((ac==0&&!(b.signExp&0x8000))||(ac==3&&(b.signExp&0x8000))){s.sw|=1;m_indefinite(&a);}
                else if(b.signExp&0x8000){a.signif=0;a.signExp&=0x8000;}
                else {a.signif=0x8000000000000000ULL;a.signExp|=0x7fff;}
                m_set(&s,0,&a);ok=1;goto done;
            }
            if(ac==0||ac==3){ok=1;goto done;}
            if(m_to_int_exact(&b,64,&scale)==0)scale=extF80M_to_i64(&b,softfloat_round_minMag,0);
            if(softfloat_exceptionFlags||scale>32766||scale< -32766)goto done;
            exponent=(a.signExp&0x7fff)+(int)scale;
            if(ac==1&&exponent>0&&exponent<0x7fff){a.signExp=(a.signExp&0x8000)|exponent;m_set(&s,0,&a);ok=1;goto done;}
            if(scale< -16382||scale>16383)goto done;
            b.signif=0x8000000000000000ULL;b.signExp=(unsigned short)(0x3fff+scale);
            precision=extF80_roundingPrecision;extF80_roundingPrecision=80;extF80M_mul(&a,&b,&z);extF80_roundingPrecision=precision;
            m_set(&s,0,&z);ok=1;
        }
        else if(m==0xf4){ /* FXTRACT, including signed zero and special operands. */
            int exponent,cl;unsigned int hi,lo,shift,e;
            if(m_get(&s,0,&a))goto done;
            cl=m_class(&a);e=a.signExp&0x7fffU;
            if(cl==0){s.sw|=4;b.signif=0x8000000000000000ULL;b.signExp=0xffff;}
            else if(cl==3){b=a;b.signExp=0x7fff;}
            else if(cl>=4){
                if(cl==5){s.sw|=1;if(e==0x7fff&&(a.signif>>63))a.signif|=0x4000000000000000ULL;else m_indefinite(&a);}
                b=a;
            }else{
                exponent=(int)e-0x3fff;
                if(!e){s.sw|=2;hi=(unsigned int)(a.signif>>32);lo=(unsigned int)a.signif;
                    shift=hi?__builtin_clz(hi):32U+__builtin_clz(lo);
                    a.signif<<=shift;exponent=1-0x3fff-(int)shift;}
                m_from_int(exponent,&b);a.signExp=(a.signExp&0x8000)|0x3fff;
            }
            m_set(&s,0,&b);if(!m_push(&s,&a))ok=1;
        }
        else if(m==0xf6||m==0xf7){ /* FDECSTP / FINCSTP */
            s.top=(s.top+(m==0xf6?7:1))&7;s.sw&=~M_C1;ok=1;
        }
#ifdef CONFIG_MATH_TRANSCENDENTAL
        else if(m==0xf0||m==0xf1||m==0xf2||m==0xf3||m==0xf9||m==0xfb||m==0xfe||m==0xff)ok=m_trans(&s,m);
#endif
        else if(m==0xd0)ok=1;
    }else if(op==0xdb&&m==0xe3){m_init(&s);ok=1;}
    else if(op==0xdb&&m==0xe2){s.sw&=~0x80ffU;ok=1;}
    else if(op==0xdb&&(m==0xe0||m==0xe1||m==0xe4)){ok=1;}
    else if(op==0xdf&&m==0xe0){ax=1;ok=1;}
    else if((op==0xda&&m==0xe9)||(op==0xde&&m==0xd9)){
        if(!m_get(&s,0,&a)&&!m_get(&s,1,&b)&&!m_compare(&s,&a,&b,op==0xda)&&!m_pop(&s)&&!m_pop(&s))ok=1;
    }else if(op==0xdd){
        if(k==0){m_free(&s,i);ok=1;} /* FFREE */
        else if(k==2||k==3){if(!m_get(&s,0,&a)){m_set(&s,i,&a);if(k!=3||!m_pop(&s))ok=1;}}
        else if(k==4||k==5){if(!m_get(&s,0,&a)&&!m_get(&s,i,&b)&&!m_compare(&s,&a,&b,1)&&(k!=5||!m_pop(&s)))ok=1;}
    }else if(op==0xd8||op==0xdc||op==0xde){
        if(k==2||k==3){if(op==0xd8&&!m_get(&s,0,&a)&&!m_get(&s,i,&b)&&!m_compare(&s,&a,&b,0)&&(k!=3||!m_pop(&s)))ok=1;}
        else {
            dst=op==0xd8?0:i;pop=op==0xde;
            if(m_get(&s,dst,&a)||m_get(&s,op==0xd8?i:0,&b))goto done;
            if(op!=0xd8&&k>=4)k^=1;
            if(m_arith(&s,k,&a,&b,&z))goto done;
            m_set(&s,dst,&z);if(!pop||!m_pop(&s))ok=1;
        }
    }
 done:
    if(!control){
        m_sf_end(&s);
        pending=s.sw&~s.cw&0x3fU;
        if(pending){
            /* Precise pre-computation exceptions only: no destination/store/pop
             * is committed. Keep the instruction/data pointers for diagnostics.
             * Unmasked OE/UE/PE need wrapped-result/C1 semantics, not yet supported. */
            if(pending&7U){
                struct math387_state *old=&current->math387;
                if(!old->initialized)m_init(old);
                old->sw|=s.sw&0x47U;
                if(s.sw&0x40U)old->sw=(old->sw&~M_C1)|(s.sw&M_C1);
                old->ip=s.ip;old->cs=s.cs;old->fop=s.fop;old->dp=s.dp;old->ds=s.ds;
                m_update_pending(old);sc->eip+=d.len;
                RESTORE_FLAGS(flags);return 1;
            }
            if((pending&24U)&&w&&(kind==F32||kind==F64)){
                struct math387_state *old=&current->math387;
                if(!old->initialized)m_init(old);
                old->sw=(old->sw&~M_C1)|(s.sw&0x18U);
                old->ip=s.ip;old->cs=s.cs;old->fop=s.fop;old->dp=s.dp;old->ds=s.ds;
                m_update_pending(old);sc->eip+=d.len;
                RESTORE_FLAGS(flags);return 1;
            }
            /* Precision is a post-computation exception. Commit the rounded
             * result (and specified pop). Wrapped arithmetic above is valid
             * for supported normal operands only. Other OE/UE stay fail closed. */
            if((pending&24U)&&!(ok&&(op==0xd8||op==0xdc||op==0xda||op==0xde)&&
                (k==0||k==1||k>=4)&&!w))ok=0;
        }
    }
    if(ok){
        m_update_pending(&s);
        if(w)m_copy((unsigned char *)addr,buf,n);
        current->math387=s;
        if(ax)sc->eax=(sc->eax&~0xffffU)|m_status(&s);
        sc->eip+=d.len;
    }
    RESTORE_FLAGS(flags);
    return ok;
}
#ifdef CONFIG_MATH_PROFILE
/* Separate instrumented build; no counters or printing in the speed build. */
static unsigned int m_traps,m_hits,m_misses,m_fastops,m_slowops,m_plan_batches,m_plan_ops;
#endif
/* Exact hot path for ordinary unprefixed operations. One IRQ guard, one
 * resident code-page validation for up to eight instructions. No user writes,
 * no page-in/COW, no arbitrary integer execution, no state copied per opcode.
 * Every unsupported or potentially exceptional operation falls back to the
 * transactional general decoder at the same EIP. UP only. */
#if !defined(CONFIG_MATH_NO_HOT_BATCH) && !defined(CONFIG_MATH_NO_FAST_ARITH) && !defined(CONFIG_MATH_NO_BATCH)
/* Exact 32-bit high-significand path. The low halves are zero, so normal
 * add/subtract can use the 386's native 32-bit ALU. Precision and all exponent
 * bounds are checked. Fall back to the general exact/SoftFloat path otherwise. */
static __inline__ int m_hot_arith(int op,const extFloat80_t *a,const extFloat80_t *b,extFloat80_t *z)
{
    unsigned int x=(unsigned int)(a->signif>>32),y=(unsigned int)(b->signif>>32),r,sign;
    int ea=a->signExp&0x7fff,eb=b->signExp&0x7fff,e,d;
    if((unsigned int)a->signif||(unsigned int)b->signif)goto fallback;
    if(!ea||!eb||ea==0x7fff||eb==0x7fff||!(x&0x80000000U)||!(y&0x80000000U))goto fallback;
    sign=(a->signExp^b->signExp)&0x8000;
    if(op==1&&(x==0x80000000U||y==0x80000000U)){
        r=x==0x80000000U?y:x;e=ea+eb-0x3fff;
    }else if(op==6&&y==0x80000000U){r=x;e=ea-eb+0x3fff;}
    else if(op==7&&x==0x80000000U){r=y;e=eb-ea+0x3fff;}
    else if(op==0&&!sign){
        if(ea<eb){r=x;x=y;y=r;e=ea;ea=eb;eb=e;}
        d=ea-eb;if(d>=32||(d&&(y&((1U<<d)-1))))goto fallback;
        y>>=d;r=x+y;e=ea;
        if(r<x){if(r&1)goto fallback;r=(r>>1)|0x80000000U;e++;}
        sign=a->signExp&0x8000;
    }else goto fallback;
    if(e<=0||e>=0x7fff||(extF80_roundingPrecision==32&&(r&255)))goto fallback;
    z->signif=(unsigned long long)r<<32;z->signExp=(unsigned short)(e|sign);return 1;
 fallback:return m_fast_arith(op,a,b,z);
}
/* Cache decoded, immutable-by-comparison instruction bytes only. Cache entries
 * may be shared across processes: no pointers to mappings or data are retained.
 * Every hit compares the complete cached instruction stream in a newly checked
 * code page under the same IRQ guard. Operand permissions are checked afresh.
 * All limits are bounded; no speculative page-in or user stores. */
#define M_HOT_LIMIT 16
#define M_HOT_CACHE 16
struct m_hot_op {unsigned int addr;unsigned short pair;unsigned char len,mem,load,dst,pop,arith,op,m,k,i,src;
    unsigned char action,rs,rd,topafter,setmask,clearmask,need,empty,endoff,hasdp;unsigned int lastdp;};
struct m_hot_plan {unsigned int ip;unsigned char count,bytes,stack_count;unsigned char raw[96];struct m_hot_op ops[M_HOT_LIMIT];};
#ifndef CONFIG_MATH_NO_DECODE_CACHE
static struct m_hot_plan m_plans[M_HOT_CACHE];
#endif
static int m_plan_decode(struct m_hot_plan *p,unsigned int ip)
{
    unsigned int pos=ip,page=ip&PAGE_MASK;unsigned short pair;int op,m,k,i;
    struct m_hot_op *o;
    p->ip=ip;p->count=p->bytes=p->stack_count=0;
    while(p->count<M_HOT_LIMIT&&pos<PAGE_OFFSET-1&&((pos+1)&PAGE_MASK)==page){
        __builtin_memcpy(&pair,(const void *)pos,2);op=pair&255;m=pair>>8;k=(m>>3)&7;i=m&7;
        if(op<0xd8||op>0xdf)break;
        o=&p->ops[p->count];o->pair=pair;o->len=2;o->mem=o->load=o->dst=o->pop=o->arith=0;o->addr=0;
        if(m<0xc0){
            if((m&0xc7)!=5||pos>PAGE_OFFSET-6||((pos+5)&PAGE_MASK)!=page)break;
            if(op==0xd9&&k==0){o->mem=4;o->load=1;}
            else if(op==0xdd&&k==0){o->mem=8;o->load=1;}
            else if((op==0xd8||op==0xdc)&&(k==0||k==1||k>=4)){o->mem=op==0xd8?4:8;o->arith=1;}
            else break;
            __builtin_memcpy(&o->addr,(const void *)(pos+2),4);o->len=6;
        }else if(op==0xd9&&(m==0xe8||m==0xee))o->load=1;
        else if(op==0xd9&&k==0)o->load=1;
        else if(op==0xdd&&(k==2||k==3)){o->dst=i;o->pop=k==3;}
        else if((op==0xd8||op==0xdc||op==0xde)&&(k==0||k==1||k>=4)){o->dst=op==0xd8?0:i;o->pop=op==0xde;o->arith=1;}
        else break;
        o->op=op;o->m=m;o->k=k;o->i=i;o->src=op==0xd8?i:0;
        if(o->arith&&!o->mem&&op!=0xd8&&k>=4)o->k^=1;
        pos+=o->len;p->count++;
    }
    /* Compile stack-relative register indices and cumulative occupancy masks.
     * No operand values or mapping information are retained in the plan.
     * An impossible static stack transition ends the compiled prefix. */
    {
        unsigned int top=0,set=0,clear=0,need=0,empty=0,r,w,rb,wb,off=0,lastdp=0,hasdp=0;
        for(i=0;i<p->count;i++){
            o=&p->ops[i];op=o->op;m=o->m;
            rb=wb=0;r=top;w=(top+o->dst)&7;
            if(o->load){w=(top+7)&7;wb=1U<<w;
                if(o->mem)o->action=1;
                else if(op==0xd9&&(m==0xe8||m==0xee))o->action=2;
                else {o->action=3;r=(top+o->i)&7;rb=1U<<r;}}
            else if(o->mem){o->action=4;w=top;rb=1U<<top;}
            else if(!o->arith){o->action=5;rb=1U<<top;}
            else {o->action=6;r=(top+o->src)&7;rb=(1U<<r)|(1U<<w);}
            if((rb&clear)||(wb&set))break;
            need|=rb&~(set|clear);empty|=wb&~(set|clear);
            if(need&empty)break;
            if(o->load)top=w;
            if(!(o->pop&&!o->dst&&!o->arith)){set|=1U<<w;clear&=~(1U<<w);}
            if(o->pop){clear|=1U<<top;set&=~(1U<<top);top=(top+1)&7;}
            o->rs=r;o->rd=w;o->topafter=top;o->setmask=set;o->clearmask=clear;
            o->need=need;o->empty=empty;
            off+=o->len;if(o->mem){lastdp=o->addr;hasdp=1;}
            o->endoff=(unsigned char)off;o->lastdp=lastdp;o->hasdp=(unsigned char)hasdp;
            p->stack_count++;
        }
    }
    p->bytes=(unsigned char)(pos-ip);
    /* Negative decode cache: a non-hot opcode pair is stable only if both
     * bytes are still identical and in the checked page. */
    if(!p->bytes&&ip<PAGE_OFFSET-1&&((ip+1)&PAGE_MASK)==page)p->bytes=2;
    if(p->bytes)m_copy(p->raw,(const unsigned char *)ip,p->bytes);
    return p->count;
}
#ifndef CONFIG_MATH_NO_DECODE_CACHE
static int m_plan_matches(const struct m_hot_plan *p,unsigned int ip)
{
    unsigned int n=p->bytes,a,b,i=0;
    if(p->ip!=ip||!n||((ip+n-1)&PAGE_MASK)!=(ip&PAGE_MASK))return 0;
    while(i+16<=n){
        unsigned int x0,x1,x2,x3,y0,y1,y2,y3;
        __builtin_memcpy(&x0,p->raw+i,4);__builtin_memcpy(&y0,(const void *)(ip+i),4);
        __builtin_memcpy(&x1,p->raw+i+4,4);__builtin_memcpy(&y1,(const void *)(ip+i+4),4);
        __builtin_memcpy(&x2,p->raw+i+8,4);__builtin_memcpy(&y2,(const void *)(ip+i+8),4);
        __builtin_memcpy(&x3,p->raw+i+12,4);__builtin_memcpy(&y3,(const void *)(ip+i+12),4);
        if((x0^y0)|(x1^y1)|(x2^y2)|(x3^y3))return 0;i+=16;
    }
    while(i+4<=n){__builtin_memcpy(&a,p->raw+i,4);__builtin_memcpy(&b,(const void *)(ip+i),4);if(a!=b)return 0;i+=4;}
    while(i<n){if(p->raw[i]!=*(const unsigned char *)(ip+i))return 0;i++;}
    return 1;
}
#endif

/* Inline positive, exact high-word arithmetic for compiled stack plans.
 * No float types, no rounding shortcut unless every discarded bit is zero.
 * A miss leaves the output untouched and uses the general arithmetic path. */
static __inline__ __attribute__((always_inline)) int m_plan_high(int op,unsigned int x,unsigned int ae,unsigned int y,unsigned int be,unsigned int *hi,unsigned int *exp)
{
    unsigned int r,tmp;
    int e,d;
    if(ae>=0x7fff||be>=0x7fff)return 0;
    if(op==0&&(!ae||!be)){
        if(!ae&&!x&&be&&(y&0x80000000U)){r=y;e=be;}
        else if(!be&&!y&&ae&&(x&0x80000000U)){r=x;e=ae;}
        else return 0;
    }else{
        if(!ae||!be||!(x&y&0x80000000U))return 0;
        if(op==1&&(x==0x80000000U||y==0x80000000U)){r=x==0x80000000U?y:x;e=(int)ae+be-0x3fff;}
        else if(op==6&&y==0x80000000U){r=x;e=(int)ae-be+0x3fff;}
        else if(op==7&&x==0x80000000U){r=y;e=(int)be-ae+0x3fff;}
        else if(op==0){
            if(ae<be){tmp=x;x=y;y=tmp;tmp=ae;ae=be;be=tmp;}
            d=ae-be;if(d>=32||(d&&(y&((1U<<d)-1))))return 0;
            y>>=d;r=x+y;e=ae;
            if(r<x){if(r&1)return 0;r=(r>>1)|0x80000000U;e++;}
        }else return 0;
    }
    if(e<=0||e>=0x7fff||(extF80_roundingPrecision==32&&(r&255)))return 0;
    *hi=r;*exp=(unsigned int)e;return 1;
}
static __inline__ __attribute__((always_inline)) int m_plan_exact(int op,unsigned long long as,unsigned int ae,unsigned long long bs,unsigned int be,extFloat80_t *z)
{
    unsigned int h,e;
    if((unsigned int)as||(unsigned int)bs||!m_plan_high(op,(unsigned int)(as>>32),ae,(unsigned int)(bs>>32),be,&h,&e))return 0;
    z->signif=(unsigned long long)h<<32;z->signExp=(unsigned short)e;return 1;
}
/* Write exact operations straight into the physical register slots. The
 * low word, exponent, and occupancy have been verified before committing. */
static __inline__ __attribute__((always_inline)) int m_plan_reg_alu(struct math387_state *s,unsigned int rd,int op,unsigned long long bs,unsigned int be)
{
    unsigned long long as=s->sig[rd];unsigned int h,e;
    if((unsigned int)as||(unsigned int)bs||!m_plan_high(op,(unsigned int)(as>>32),s->exp[rd],(unsigned int)(bs>>32),be,&h,&e))return 0;
    s->sig[rd]=(unsigned long long)h<<32;s->exp[rd]=(unsigned short)e;return 1;
}
/* Rotate an 8-bit relative stack mask into physical slot order. */
static __inline__ unsigned int m_rot8(unsigned int x,unsigned int n)
{return ((x<<n)|(x>>(8-n)))&255U;}
#ifndef CONFIG_MATH_NO_STACK_PLAN
/* Spread each physical-slot bit to its two tag bits. */
static __inline__ unsigned int m_tag_mask(unsigned int v)
{
    v=(v|(v<<4))&0x0f0fU;
    v=(v|(v<<2))&0x3333U;
    v=(v|(v<<1))&0x5555U;
    return v|(v<<1);
}
/* Execute the compiled prefix with all stack occupancy conditions checked
 * once. The memory read checks remain live, under the caller's IRQ guard.
 * On an arithmetic or memory miss, publish precisely the completed prefix. */
static int m_stack_plan(struct math387_state *s,struct sigcontext *sc,const struct m_hot_plan *p,int limit,int *terminal)
{
    unsigned int top=s->top,used=s->used,rel=m_rot8(used,(8-top)&7),ip=sc->eip,page=ip&PAGE_MASK;
    unsigned int readpage=~0U,addr,lo,hi,rs,rd,dirty,bit,slot,tag,cleared;
    int n=0,max=p->stack_count,op;
    int flat=(sc->ds&0xffffU)==(USER_DS|USER_PL)&&(sc->oldss&0xffffU)==(USER_DS|USER_PL);
    const struct m_hot_op *o,*last;
    extFloat80_t a,b,z;
    if(max>limit)max=limit;
    if(!max)return 0;
    o=&p->ops[max-1];
    if((rel&o->need)!=o->need||(rel&o->empty))return 0;
    for(n=0;n<max;n++){
        o=&p->ops[n];rd=(top+o->rd)&7;
        switch(o->action){
        case 1:case 4:
            if(!flat)goto finish;
            addr=o->addr;
            if(addr>=PAGE_OFFSET||(unsigned int)o->mem>PAGE_OFFSET-addr)goto finish;
            if((addr&PAGE_MASK)==((addr+o->mem-1)&PAGE_MASK)){
                if((addr&PAGE_MASK)!=page&&(addr&PAGE_MASK)!=readpage){if(!compat386_user_page_ready(addr,0))goto finish;readpage=addr&PAGE_MASK;}
            }else if(!m_ready(addr,o->mem,0))goto finish;
            __builtin_memcpy(&lo,(const void *)addr,4);
            if(o->mem==8){__builtin_memcpy(&hi,(const void *)(addr+4),4);if(!m_widen64(((unsigned long long)hi<<32)|lo,&b))goto finish;}
            else if(!m_widen32(lo,&b))goto finish;
            if(o->action==1)z=b;
            else {
                if(m_plan_reg_alu(s,rd,o->k,b.signif,b.signExp))continue;
                a.signif=s->sig[rd];a.signExp=s->exp[rd];if(!m_hot_arith(o->k,&a,&b,&z))goto finish;
            }
            break;
        case 2:
            z.signif=o->m==0xe8?0x8000000000000000ULL:0;z.signExp=o->m==0xe8?0x3fff:0;break;
        case 5:if(o->pop&&!o->dst)continue;
            /* fall through */
        case 3:
            rs=(top+o->rs)&7;z.signif=s->sig[rs];z.signExp=s->exp[rs];break;
        case 6:
            rs=(top+o->rs)&7;
            if(m_plan_reg_alu(s,rd,o->k,s->sig[rs],s->exp[rs]))continue;
            a.signif=s->sig[rd];a.signExp=s->exp[rd];b.signif=s->sig[rs];b.signExp=s->exp[rs];
            if(!m_hot_arith(o->k,&a,&b,&z))goto finish;break;
        default:goto finish;
        }
        if(!(o->pop&&!o->dst&&!o->arith)){s->sig[rd]=z.signif;s->exp[rd]=z.signExp;}
    }
 finish:
    if(!n)return 0;
    last=&p->ops[n-1];ip+=last->endoff;
    dirty=m_rot8(last->setmask,top);cleared=m_rot8(last->clearmask,top);
    s->used=(used|dirty)&~cleared;s->top=(top+last->topafter)&7;
    s->tag|=m_tag_mask(cleared);
    while(dirty){slot=__builtin_ctz(dirty);bit=1U<<slot;dirty&=~bit;
        z.signif=s->sig[slot];z.signExp=s->exp[slot];tag=m_tag(&z);
        s->tag=(s->tag&~(3U<<(2*slot)))|(tag<<(2*slot));}
    s->sw&=~M_C1;s->ip=ip-last->len;s->cs=(unsigned short)sc->cs;s->fop=((last->op&7)<<8)|last->m;
    if(last->hasdp){s->dp=last->lastdp;s->ds=(unsigned short)sc->ds;}
    sc->eip=ip;
    if(ip<PAGE_OFFSET&&(ip&PAGE_MASK)==page){op=*(const unsigned char *)ip;
        if((op<0xd8||op>0xdf)&&op!=0x66&&op!=0x67&&op!=0x26&&op!=0x2e&&op!=0x36&&op!=0x3e&&op!=0x64&&op!=0x65&&op!=0x9b){*terminal=1;
#ifndef CONFIG_MATH_NO_BRIDGE
        if(op>=0x40&&op<=0x4f&&op!=0x44&&op!=0x4c&&((ip+2)&PAGE_MASK)==page&&ip<PAGE_OFFSET-3){unsigned int cc=*(const unsigned char *)(ip+1);if(cc>=0x70&&cc<=0x7f)*terminal=2;}
#endif
        }}
    return n;
}
#endif

static int m_hot_batch(struct sigcontext *sc,int limit,int *terminal)
{
    struct math387_state *s;struct m_hot_plan *p;
#ifdef CONFIG_MATH_NO_DECODE_CACHE
    struct m_hot_plan local;
#endif
    const struct m_hot_op *o;
    extFloat80_t a,b,z;
    unsigned int flags,ip,page,readpage=~0U,addr,lo,hi,lastip=0,lastdp=0,lastfop=0,dirty=0,bit,slot,tag;int op,m,k,i,n=0,idx,hasdp=0;unsigned int top,used,srcslot,dstslot;
    *terminal=0;
    if(limit<=0||(sc->cs&0xffffU)!=(USER_CS|USER_PL)||(sc->eflags&(0x20000U|0x100U)))return 0;
    ip=sc->eip;if(ip>=PAGE_OFFSET-1)return 0;
    SAVE_FLAGS(flags);CLI();s=&current->math387;
    if(!s->initialized||(s->cw&0x3f)!=0x3f||(s->sw&0x8080)||!compat386_user_page_ready(ip,0))goto out;
    page=ip&PAGE_MASK;
    op=*(const unsigned char *)ip;
    /* A previous emulated op may be followed by an ordinary instruction.
     * Do not dispatch the full decoder again for that terminal byte. */
    if((op<0xd8||op>0xdf)&&op!=0x66&&op!=0x67&&op!=0x26&&op!=0x2e&&op!=0x36&&op!=0x3e&&op!=0x64&&op!=0x65&&op!=0x9b){*terminal=1;goto out;}
#ifndef CONFIG_MATH_NO_DECODE_CACHE
    p=&m_plans[(ip^(ip>>5))&(M_HOT_CACHE-1)];
    if(!m_plan_matches(p,ip)){
#ifdef CONFIG_MATH_PROFILE
        m_misses++;
#endif
        m_plan_decode(p,ip);
    }else{
#ifdef CONFIG_MATH_PROFILE
        m_hits++;
#endif
    }
#else
    p=&local;m_plan_decode(p,ip);
#endif
    if(!p->count)goto out;
    /* The exact path only needs precision, not SoftFloat rounding/flags. */
    extF80_roundingPrecision=(s->cw&0x300)==0?32:((s->cw&0x300)==0x200?64:80);
#ifndef CONFIG_MATH_NO_STACK_PLAN
    n=m_stack_plan(s,sc,p,limit,terminal);
    if(n){
#ifdef CONFIG_MATH_PROFILE
        m_fastops+=n;m_plan_batches++;m_plan_ops+=n;
#endif
        goto out;
    }
#endif
    top=s->top;used=s->used;
    for(idx=0;idx<p->count&&n<limit;idx++){
        o=&p->ops[idx];op=o->op;m=o->m;k=o->k;i=o->i;addr=o->addr;
        if(o->load&&(used&(1U<<((top+7)&7))))break;
        if(o->mem){
            if((sc->ds&0xffffU)!=(USER_DS|USER_PL)||(sc->oldss&0xffffU)!=(USER_DS|USER_PL))break;
            if(addr>=PAGE_OFFSET||(unsigned int)o->mem>PAGE_OFFSET-addr)break;
            if((addr&PAGE_MASK)==((addr+o->mem-1)&PAGE_MASK)){
                if((addr&PAGE_MASK)!=page&&(addr&PAGE_MASK)!=readpage){if(!compat386_user_page_ready(addr,0))break;readpage=addr&PAGE_MASK;}
            }else if(!m_ready(addr,o->mem,0))break;
            __builtin_memcpy(&lo,(const void *)addr,4);
            if(o->mem==8){__builtin_memcpy(&hi,(const void *)(addr+4),4);if(!m_widen64(((unsigned long long)hi<<32)|lo,&b))break;}
            else if(!m_widen32(lo,&b))break;
            if(o->load)z=b;
            else {if(!(used&(1U<<top)))break;a.signif=s->sig[top];a.signExp=s->exp[top];if(!m_hot_arith(k,&a,&b,&z))break;}
        }else if(op==0xd9&&(m==0xe8||m==0xee)){
            z.signif=m==0xe8?0x8000000000000000ULL:0;z.signExp=m==0xe8?0x3fff:0;
        }else if(o->load){slot=(top+i)&7;if(!(used&(1U<<slot)))break;z.signif=s->sig[slot];z.signExp=s->exp[slot];}
        else if(!o->arith){if(!(used&(1U<<top)))break;z.signif=s->sig[top];z.signExp=s->exp[top];}
        else{
            dstslot=(top+o->dst)&7;srcslot=(top+o->src)&7;
            bit=(1U<<dstslot)|(1U<<srcslot);if((used&bit)!=bit)break;
            a.signif=s->sig[dstslot];a.signExp=s->exp[dstslot];b.signif=s->sig[srcslot];b.signExp=s->exp[srcslot];
            if(!m_hot_arith(k,&a,&b,&z))break;
        }
        lastip=ip;lastfop=((op&7)<<8)|m;
        if(o->mem){lastdp=addr;hasdp=1;}
        /* Update only register data and occupancy in the hot loop. Tags
         * are architectural state, but no eligible op observes them directly.
         * Recompute only modified physical slots at the end of the batch. */
        if(o->load){top=(top+7)&7;slot=top;}
        else slot=(top+o->dst)&7;
        if(!(o->pop&&!o->dst&&!o->arith)){
            bit=1U<<slot;s->sig[slot]=z.signif;s->exp[slot]=z.signExp;used|=bit;dirty|=bit;
        }
        if(o->pop){bit=1U<<top;used&=~bit;dirty|=bit;top=(top+1)&7;}
        ip+=o->len;n++;
    }
    /* Check the following byte now rather than cache the terminal decision. */
    if(ip<PAGE_OFFSET&&(ip&PAGE_MASK)==page){op=*(const unsigned char *)ip;
        if((op<0xd8||op>0xdf)&&op!=0x66&&op!=0x67&&op!=0x26&&op!=0x2e&&op!=0x36&&op!=0x3e&&op!=0x64&&op!=0x65&&op!=0x9b){*terminal=1;
#ifndef CONFIG_MATH_NO_BRIDGE
        if(op>=0x40&&op<=0x4f&&op!=0x44&&op!=0x4c&&((ip+2)&PAGE_MASK)==page&&ip<PAGE_OFFSET-3){unsigned int cc=*(const unsigned char *)(ip+1);if(cc>=0x70&&cc<=0x7f)*terminal=2;}
#endif
        }}
    s->top=top;s->used=used;
    while(dirty){slot=__builtin_ctz(dirty);bit=1U<<slot;dirty&=~bit;
        if(!(s->used&bit))tag=3;else{z.signif=s->sig[slot];z.signExp=s->exp[slot];tag=m_tag(&z);}
        s->tag=(s->tag&~(3U<<(2*slot)))|(tag<<(2*slot));
    }
    if(n){s->sw&=~M_C1;s->ip=lastip;s->cs=(unsigned short)sc->cs;s->fop=(unsigned short)lastfop;
        if(hasdp){s->dp=lastdp;s->ds=(unsigned short)sc->ds;}}
    sc->eip=ip;
#ifdef CONFIG_MATH_PROFILE
    m_fastops+=n;
#endif
 out:RESTORE_FLAGS(flags);return n;
}
#endif
/* Optional bounded integer bridge for a register-only INC/DEC + short Jcc.
 * No user memory writes, no arbitrary integer interpreter, no instruction
 * crossing a page, and no debug/single-step/RF execution. Commit only if
 * the selected successor starts an x87 instruction on the validated page.
 * The ordinary exception epilogue still checks signals and scheduling.
 * At most three bridges and 24 x87 instructions per entry. */
#if !defined(CONFIG_MATH_NO_BRIDGE) && !defined(CONFIG_MATH_NO_HOT_BATCH) && !defined(CONFIG_MATH_NO_FAST_ARITH) && !defined(CONFIG_MATH_NO_BATCH)
static int m_bridge(struct sigcontext *sc)
{
    unsigned int ip=sc->eip,page=ip&PAGE_MASK,flags,op,cc,reg,a,z,f,target;
    int take,delta,sign,overflow;
    const unsigned char *p;
    if((sc->cs&0xffffU)!=(USER_CS|USER_PL)||(sc->eflags&0x30100U)||ip>=PAGE_OFFSET-3||((ip+2)&PAGE_MASK)!=page)return 0;
    SAVE_FLAGS(flags);CLI();
    if(!compat386_user_page_ready(ip,0))goto no;
    p=(const unsigned char *)ip;op=p[0];cc=p[1];
    if(op<0x40||op>0x4f||cc<0x70||cc>0x7f)goto no;
    reg=op&7;if(reg==4)goto no; /* leave stack-pointer changes to CPU */
    a=reg32(sc,reg);delta=(op&8)?-1:1;z=a+(unsigned int)delta;
    /* Reconstruct the precise five INC/DEC arithmetic flags.
     * Do not import host IF, DF, or CF. The guest CF is preserved. */
    f=(sc->eflags&~0x8d4U)|((a^z)&0x10U)|(z&0x80000000U?0x80U:0)|(!z?0x40U:0);
    if((delta<0&&a==0x80000000U)||(delta>0&&a==0x7fffffffU))f|=0x800U;
    if(!__builtin_parity(z&255U))f|=4;
    sign=(f&0x80)!=0;overflow=(f&0x800)!=0;
    switch((cc>>1)&7){case 0:take=overflow;break;case 1:take=(f&1)!=0;break;
    case 2:take=(f&0x40)!=0;break;case 3:take=(f&0x41)!=0;break;
    case 4:take=sign;break;case 5:take=(f&4)!=0;break;
    case 6:take=sign!=overflow;break;default:take=(f&0x40)||sign!=overflow;break;}
    if(cc&1)take=!take;
    target=ip+3+(take?(int)(signed char)p[2]:0);
    if(target>=PAGE_OFFSET-1||(target&PAGE_MASK)!=page||((target+1)&PAGE_MASK)!=page)goto no;
    op=*(const unsigned char *)target;if(op<0xd8||op>0xdf)goto no;
    set32(sc,reg,z);sc->eflags=f;sc->eip=target;
    RESTORE_FLAGS(flags);return 1;
 no:RESTORE_FLAGS(flags);return 0;
}
#endif
/* Slow path stays bounded and retains checked demand paging, COW, and
 * special-value processing. Each hot batch is bounded and cannot page in. */
int math387_emulate(struct sigcontext *sc)
{
    int r,n=0,terminal=0;
#ifndef CONFIG_MATH_NO_BRIDGE
    int bridges=0;
#endif
#ifdef CONFIG_MATH_PROFILE
    if((++m_traps&4095U)==0){printk("x87 profile: traps=%u cache_hits=%u cache_misses=%u fast_ops=%u slow_ops=%u\n",m_traps,m_hits,m_misses,m_fastops,m_slowops);printk("x87 profile: stack_plan_batches=%u stack_plan_ops=%u\n",m_plan_batches,m_plan_ops);}
#endif
#if !defined(CONFIG_MATH_NO_HOT_BATCH) && !defined(CONFIG_MATH_NO_FAST_ARITH) && !defined(CONFIG_MATH_NO_BATCH)
    n=m_hot_batch(sc,M_HOT_LIMIT,&terminal);
    if(n==M_HOT_LIMIT)return 1;
#if !defined(CONFIG_MATH_NO_BRIDGE)
    while(n&&terminal==2&&n<24&&bridges<3&&m_bridge(sc)){
        int more;bridges++;
        more=m_hot_batch(sc,24-n,&terminal);
        if(!more)return 1;
        n+=more;
    }
#endif
    if(n>=M_HOT_LIMIT||(n&&terminal))return 1;
#endif
    r=math387_one(sc,n!=0);
#ifdef CONFIG_MATH_PROFILE
    if(r==1)m_slowops++;
#endif
    if(r!=1)return n?1:r;
    n++;
#ifndef CONFIG_MATH_NO_BATCH
    while(n<16){
#if !defined(CONFIG_MATH_NO_HOT_BATCH) && !defined(CONFIG_MATH_NO_FAST_ARITH) && !defined(CONFIG_MATH_NO_BATCH)
        n+=m_hot_batch(sc,M_HOT_LIMIT-n,&terminal);if(n==M_HOT_LIMIT||terminal)break;
#endif
        if(math387_one(sc,1)!=1)break;n++;
#ifdef CONFIG_MATH_PROFILE
        m_slowops++;
#endif
    }
#endif
    (void)terminal;
    return 1;
}
#endif
