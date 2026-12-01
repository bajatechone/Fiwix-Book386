/* Host reference shim, not Berkeley SoftFloat and not kernel code. */
#include <string.h>
#include <math.h>
#include <fenv.h>
#include "softfloat.h"
uint_fast8_t softfloat_roundingMode,extF80_roundingPrecision,softfloat_exceptionFlags;
static long double rd(const extFloat80_t *a){long double x=0;memcpy(&x,&a->signif,8);memcpy((char *)&x+8,&a->signExp,2);return x;}
static void wr(long double x,extFloat80_t *a){memcpy(&a->signif,&x,8);memcpy(&a->signExp,(char *)&x+8,2);}
static void round_mode(void){static const int modes[]={FE_TONEAREST,FE_TOWARDZERO,FE_DOWNWARD,FE_UPWARD};fesetround(modes[softfloat_roundingMode&3]);}
static void collect(void){int f=fetestexcept(FE_ALL_EXCEPT);if(f&FE_INVALID)softfloat_exceptionFlags|=16;if(f&FE_DIVBYZERO)softfloat_exceptionFlags|=8;if(f&FE_OVERFLOW)softfloat_exceptionFlags|=4;if(f&FE_UNDERFLOW)softfloat_exceptionFlags|=2;if(f&FE_INEXACT)softfloat_exceptionFlags|=1;}
void i32_to_extF80M(int32_t a,extFloat80_t *b){wr(a,b);}
void i64_to_extF80M(int64_t a,extFloat80_t *b){wr(a,b);}
void f32_to_extF80M(float32_t a,extFloat80_t *b){float x;memcpy(&x,&a.v,4);wr(x,b);}
void f64_to_extF80M(float64_t a,extFloat80_t *b){double x;memcpy(&x,&a.v,8);wr(x,b);}
float32_t extF80M_to_f32(const extFloat80_t *a){float32_t r;volatile float x;round_mode();feclearexcept(FE_ALL_EXCEPT);x=rd(a);memcpy(&r.v,(const void *)&x,4);collect();return r;}
float64_t extF80M_to_f64(const extFloat80_t *a){float64_t r;volatile double x;round_mode();feclearexcept(FE_ALL_EXCEPT);x=rd(a);memcpy(&r.v,(const void *)&x,8);collect();return r;}
int_fast64_t extF80M_to_i64(const extFloat80_t *a,uint_fast8_t mode,bool exact){long double x=rd(a);uint_fast8_t old=softfloat_roundingMode;(void)exact;softfloat_roundingMode=mode;round_mode();feclearexcept(FE_ALL_EXCEPT);x=rintl(x);if(!isfinite(x)||x>=0x1p63L||x< -0x1p63L){softfloat_exceptionFlags|=16;x=-0x1p63L;}else collect();softfloat_roundingMode=old;round_mode();return (int_fast64_t)x;}
bool extF80M_eq(const extFloat80_t *a,const extFloat80_t *b){return rd(a)==rd(b);}
bool extF80M_lt(const extFloat80_t *a,const extFloat80_t *b){return rd(a)<rd(b);}
static unsigned short pc_enter(void){unsigned short old,cw;__asm__ volatile("fnstcw %0":"=m"(old));cw=(old&~0x300U)|(extF80_roundingPrecision==32?0:extF80_roundingPrecision==64?0x200:0x300);__asm__ volatile("fldcw %0"::"m"(cw):"memory");return old;}
static void pc_leave(unsigned short cw){__asm__ volatile("fldcw %0"::"m"(cw):"memory");}
#define OP(name,op) void extF80M_##name(const extFloat80_t *a,const extFloat80_t *b,extFloat80_t *z){unsigned short cw;round_mode();cw=pc_enter();feclearexcept(FE_ALL_EXCEPT);wr(rd(a) op rd(b),z);collect();pc_leave(cw);}
OP(add,+) OP(sub,-) OP(mul,*) OP(div,/)
void extF80M_sqrt(const extFloat80_t *a,extFloat80_t *z){round_mode();feclearexcept(FE_ALL_EXCEPT);wr(sqrtl(rd(a)),z);collect();}
void extF80M_roundToInt(const extFloat80_t *a,uint_fast8_t mode,bool exact,extFloat80_t *z){uint_fast8_t old=softfloat_roundingMode;(void)exact;softfloat_roundingMode=mode;round_mode();wr(rintl(rd(a)),z);softfloat_roundingMode=old;round_mode();}
#ifdef CONFIG_MATH_TRANSCENDENTAL
#include <quadmath.h>
static __float128 qr(const float128_t *a){__float128 x;memcpy(&x,a->v,16);return x;}
static void qw(__float128 x,float128_t *a){memcpy(a->v,&x,16);}
void i32_to_f128M(int32_t a,float128_t *b){qw(a,b);}
void i64_to_f128M(int64_t a,float128_t *b){qw(a,b);}
void extF80M_to_f128M(const extFloat80_t *a,float128_t *b){qw(rd(a),b);}
void f128M_to_extF80M(const float128_t *a,extFloat80_t *b){round_mode();wr((long double)qr(a),b);}
int_fast64_t f128M_to_i64(const float128_t *a,uint_fast8_t mode,bool exact){uint_fast8_t old=softfloat_roundingMode;__float128 x;(void)exact;softfloat_roundingMode=mode;round_mode();x=rintq(qr(a));softfloat_roundingMode=old;round_mode();return (int_fast64_t)x;}
#define QOP(name,op) void f128M_##name(const float128_t *a,const float128_t *b,float128_t *z){round_mode();qw(qr(a) op qr(b),z);}
QOP(add,+) QOP(sub,-) QOP(mul,*) QOP(div,/)
bool f128M_lt(const float128_t *a,const float128_t *b){return qr(a)<qr(b);}
#endif
