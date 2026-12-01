/* Host-side mock Fiwix integration: real or shim SoftFloat selected at link. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <fiwix/process.h>
#include <fiwix/sigcontext.h>
#include <fiwix/math387-state.h>
#include "softfloat.h"
static struct proc proc1,proc2;
struct proc *current=&proc1;
static unsigned char code[4096] __attribute__((aligned(4096)));
static unsigned char data[8192] __attribute__((aligned(4096)));
static unsigned int protected_page=0,not_present=0;
static unsigned int prepares=0,readies=0;
static unsigned int address(const void *p){uintptr_t x=(uintptr_t)p;if(x>0xffffffffU)abort();return (unsigned int)x;}
int compat386_user_page_ready(unsigned int a,int w){readies++;if((a&~4095U)==not_present)return 0;if(a>=address(code)&&a<address(code)+sizeof(code))return !w;if(a>=address(data)&&a<address(data)+sizeof(data))return !(w&&(a&~4095U)==protected_page);return 0;}
int compat386_prepare_user_page(unsigned int a,int w,struct sigcontext *s){(void)s;prepares++;if((a&~4095U)==not_present)not_present=0;return compat386_user_page_ready(a,w)?0:-1;}
int math387_emulate(struct sigcontext *);
extern int test_plan_exact(int,const extFloat80_t *,const extFloat80_t *,extFloat80_t *);
extern int test_hot(int,const extFloat80_t *,const extFloat80_t *,extFloat80_t *);
extern int test_fast(int,const extFloat80_t *,const extFloat80_t *,extFloat80_t *);
static int checks=0;
#define CHECK(x) do{checks++;if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static struct sigcontext sc;
static int run(const unsigned char *p,unsigned n){memset(code,0x90,sizeof(code));memcpy(code,p,n);sc.eip=address(code);return math387_emulate(&sc);}
static void ins(unsigned char a,unsigned char b){unsigned char p[]={a,b};CHECK(run(p,2)==1);CHECK(sc.eip==address(code)+2);}
static void memins(unsigned char op,unsigned char mod,unsigned int off){unsigned char p[]={op,mod,0,0,0,0};unsigned a=address(data)+off;memcpy(p+2,&a,4);CHECK(run(p,6)==1);CHECK(sc.eip==address(code)+6);}
static void fld(double x){memcpy(data,&x,8);memins(0xdd,0x05,0);}
static double fstp(void){double x;memins(0xdd,0x1d,8);memcpy(&x,data+8,8);return x;}
static unsigned status(void){ins(0xdf,0xe0);return sc.eax&0xffff;}
int main(void){
 unsigned char seq[]={0xd9,0xe8,0xd9,0xe8,0xde,0xc1,0xd9,0xfa};
 unsigned char store[]={0xdd,0x1d,0,0,0,0};unsigned a;double x;struct math387_state before;
 sc.cs=0x1b;sc.ds=sc.oldss=sc.es=sc.fs=sc.gs=0x23;
 ins(0xdb,0xe3);CHECK(run(seq,sizeof(seq))==1);CHECK(sc.eip==address(code)+sizeof(seq));CHECK(fstp()==1.4142135623730951);
 fld(3.5);ins(0xd9,0xfc);CHECK(fstp()==4.0);
 fld(3);fld(5);ins(0xd9,0xf8);CHECK((status()&0x4700)==0x0200);CHECK(fstp()==2);CHECK(fstp()==3);
 fld(3);fld(5);ins(0xd9,0xf5);CHECK((status()&0x4700)==0x4000);CHECK(fstp()==-1);CHECK(fstp()==3);
 fld(3);fld(0x1p100);ins(0xd9,0xf8);CHECK(status()&0x0400);while(status()&0x0400)ins(0xd9,0xf8);CHECK(fstp()==1);CHECK(fstp()==3);
 fld(3);fld(2);ins(0xd9,0xfd);CHECK(fstp()==16);CHECK(fstp()==3);
 fld(12);ins(0xd9,0xf4);CHECK(fstp()==1.5);CHECK(fstp()==3);
 fld(7);fld(9);memins(0xdd,0x35,100); /* FNSAVE */
 CHECK(current->math387.used==0);memins(0xdd,0x25,100);CHECK(fstp()==9);CHECK(fstp()==7);
 /* BCD roundtrip, explicit segment prefix, and quiet NaN comparison. */
 {unsigned char bcd[10]={0x21,0x43,0x65,0x87,0x09,0,0,0,0,0x80};memcpy(data+128,bcd,10);
 memins(0xdf,0x25,128);CHECK(fstp()==-987654321.0);fld(-987654321.0);memins(0xdf,0x35,140);CHECK(!memcmp(data+140,bcd,10));}
 {unsigned char p[]={0x64,0xdd,0x05,0,0,0,0};double v=2;memcpy(data,&v,8);a=address(data);memcpy(p+3,&a,4);CHECK(run(p,7)==1);CHECK(fstp()==2);}
 {unsigned char nan80[10]={0,0,0,0,0,0,0,0xc0,0xff,0x7f};memcpy(data+128,nan80,10);fld(1);memins(0xdb,0x2d,128);ins(0xda,0xe9);CHECK((status()&0x4500)==0x4500);}
 fld(10);current=&proc2;ins(0xdb,0xe3);fld(20);CHECK(fstp()==20);current=&proc1;CHECK(fstp()==10);
 fld(42);before=current->math387; a=address(data)+4092;memcpy(store+2,&a,4);protected_page=address(data)+4096;
 memset(data+4092,0xab,8);CHECK(run(store,6)==-1);CHECK(sc.eip==address(code));CHECK(!memcmp(&before,&current->math387,sizeof(before)));for(int i=0;i<8;i++)CHECK(data[4092+i]==0xab);protected_page=0;
 CHECK(run(store,6)==1);memcpy(&x,data+4092,8);CHECK(x==42);
 /* A speculative second instruction must not page in an operand. */
 {unsigned char p[]={0xd9,0xe8,0xdd,0x05,0,0,0,0};a=address(data)+4096;memcpy(p+4,&a,4);not_present=a;prepares=0;CHECK(run(p,8)==1);CHECK(sc.eip==address(code)+2);CHECK(not_present==a);CHECK(prepares==0);not_present=0;CHECK(fstp()==1);}
#ifdef CONFIG_MATH_TRANSCENDENTAL
 /* These comparisons are ordinary finite-domain checks, not a 387 ROM audit. */
 for(int i=-32;i<=32;i++){
    double v=i*0.125;
    fld(v);ins(0xd9,0xfe);CHECK(fabs(fstp()-sin(v))<1e-14);
    fld(v);ins(0xd9,0xff);CHECK(fabs(fstp()-cos(v))<1e-14);
    fld(v);ins(0xd9,0xfb);CHECK(fabs(fstp()-cos(v))<1e-14);CHECK(fabs(fstp()-sin(v))<1e-14);
    fld(v);ins(0xd9,0xf2);CHECK(fstp()==1);CHECK(fabs(fstp()-tan(v))<1e-12);
    fld(v);fld(0.75);ins(0xd9,0xf3);CHECK(fabs(fstp()-atan2(v,0.75))<1e-14);
    fld(2);fld(v+4.25);ins(0xd9,0xf1);CHECK(fabs(fstp()-2*log2(v+4.25))<1e-14);
    fld(2);fld(v/16);ins(0xd9,0xf9);CHECK(fabs(fstp()-2*log1p(v/16)/log(2))<1e-14);
    fld(v/4);ins(0xd9,0xf0);CHECK(fabs(fstp()-expm1(v/4*log(2)))<1e-14);
 }
 fld(0x1p63);ins(0xd9,0xfe);CHECK(status()&0x400);CHECK(fstp()==0x1p63);
#endif
 /* Masked exceptions, signed indefinite integer, directed ROM constants. */
 ins(0xdb,0xe3);fld(1);fld(0);ins(0xde,0xf9); /* FDIVP ST1,ST0 */
 CHECK((status()&4)!=0);CHECK(isinf(fstp()));
 ins(0xdb,0xe3);fld(-1);ins(0xd9,0xfa);CHECK((status()&1)!=0);CHECK(isnan(fstp()));
 ins(0xdb,0xe3);fld(40000);memins(0xdf,0x1d,16);CHECK((status()&1)!=0);CHECK(data[16]==0&&data[17]==0x80);
 ins(0xdb,0xe3);memins(0xdb,0x3d,16);CHECK((status()&0x41)==0x41);CHECK(data[23]==0xc0&&data[24]==0xff&&data[25]==0xff);
 ins(0xdb,0xe3);for(int j=0;j<9;j++)ins(0xd9,0xe8);CHECK((status()&0x241)==0x241);
 ins(0xdb,0xe3);for(unsigned rc=0;rc<4;rc++){
    unsigned short cw=0x037f|(rc<<10);uint64_t sig;memcpy(data+64,&cw,2);memins(0xd9,0x2d,64);ins(0xd9,0xeb);memins(0xdb,0x3d,80);memcpy(&sig,data+80,8);CHECK(sig==((rc==1||rc==3)?0xc90fdaa22168c234ULL:0xc90fdaa22168c235ULL));
 }
 ins(0xdb,0xe3);
 /* Masked FXCH with an empty ST(1) exchanges the valid value and indefinite. */
 ins(0xdb,0xe3);fld(7);ins(0xd9,0xc9);CHECK((status()&0x241)==0x41);CHECK(isnan(fstp()));CHECK(fstp()==7);
 ins(0xdb,0xe3);
 /* Same-page decoding/read fast path should only validate opcode pair and operand. */
 {double v=1;memcpy(data,&v,8);readies=0;memins(0xdd,0x05,0);CHECK(readies<=4);CHECK(fstp()==1);}
 /* Differential test: every accepted fast-path result must equal the
  * reference extended arithmetic exactly, at full precision. */
 {uint64_t rnd=0x386;unsigned accepted=0;extFloat80_t a,b,z,ref;
   extF80_roundingPrecision=80;softfloat_roundingMode=softfloat_round_near_even;
   for(int j=0;j<12000;j++){
     int op=j%3==0?0:(j%3==1?1:6);
     rnd=rnd*6364136223846793005ULL+1;
     a.signif=(rnd|0x8000000000000000ULL)&~0xffffULL;
     a.signExp=0x3fff+(j%37)-18;
     if(j&8)a.signExp|=0x8000;
     b.signif=op==0?((rnd<<7)|0x8000000000000000ULL)&~0xffffULL:0x8000000000000000ULL;
     b.signExp=(0x3fff+(j%23)-11)|(op==0?(a.signExp&0x8000):((j&16)?0x8000:0));
     if(test_fast(op,&a,&b,&z)){
       if(op==0)extF80M_add(&a,&b,&ref);else if(op==1)extF80M_mul(&a,&b,&ref);else extF80M_div(&a,&b,&ref);
       CHECK(z.signif==ref.signif&&z.signExp==ref.signExp);accepted++;
     }
   }
   CHECK(accepted>9000);printf("%u exact fast paths compared with reference arithmetic\n",accepted);
 }
 /* Compare newly accepted exact subtract and general small-significand
  * products with reference arithmetic, under all RC/PC choices. For reduced
  * PC the accepted results are exact so the shim need not round to PC. */
 {uint64_t rnd=0x387;unsigned accepted=0;extFloat80_t a,b,z,ref;
   for(unsigned pc=0;pc<3;pc++)for(unsigned rc=0;rc<4;rc++){
     extF80_roundingPrecision=pc==0?32:(pc==1?64:80);softfloat_roundingMode=rc;
     for(int j=0;j<5000;j++){
       int op=(j%4==0?4:j%4==1?5:j%4==2?1:0);
       rnd=rnd*6364136223846793005ULL+1;
       a.signif=(rnd|0x8000000000000000ULL)&~0xffffffffffULL;
       b.signif=((rnd<<7)|0x8000000000000000ULL)&~0xffffffffffULL;
       a.signExp=(0x3fff+j%41-20)|((j&8)?0x8000:0);
       b.signExp=(0x3fff+j%31-15)|((j&16)?0x8000:0);
       if(j%31==0){b.signif=0;b.signExp=(j&16)?0x8000:0;}
       if(test_fast(op,&a,&b,&z)){
         if(op==0)extF80M_add(&a,&b,&ref);else if(op==1)extF80M_mul(&a,&b,&ref);else if(op==4)extF80M_sub(&a,&b,&ref);else extF80M_sub(&b,&a,&ref);
         CHECK(z.signif==ref.signif&&z.signExp==ref.signExp);accepted++;
       }
     }
   }
   CHECK(accepted>20000);printf("%u new exact arithmetic cases compared with reference\n",accepted);
 }
 /* Original benchmark instruction sequence, repeated, with no special-case
  * handling of benchmark addresses or values. Measure page validation calls. */
 {unsigned char p[]={0xd9,0xe8,0xdd,0x05,0,0,0,0,0xdc,0xc9,0xdd,0xd8,0xdc,0x35,0,0,0,0,0xde,0xc1};
   double eight=8,four=4;unsigned a=address(data)+256,b=a+8;
   memcpy(data+256,&eight,8);memcpy(data+264,&four,8);memcpy(p+4,&a,4);memcpy(p+14,&b,4);
   ins(0xdb,0xe3);ins(0xd9,0xee);readies=0;
   for(int j=0;j<1000;j++){CHECK(run(p,sizeof(p))==1);CHECK(sc.eip==address(code)+sizeof(p));}
   printf("benchmark-like 1000 iterations: %u page validation calls\n",readies);
   CHECK(fstp()==2000);
 }
 /* Refuse unreadable pages and page crossings before the fast path commits. */
 {unsigned char p[]={0xd9,0xe8,0xdd,0x05,0,0,0,0};unsigned a=address(data)+4092;memcpy(p+4,&a,4);
   not_present=address(data)+4096;prepares=0;CHECK(run(p,sizeof(p))==1);CHECK(sc.eip==address(code)+2);CHECK(prepares==0);not_present=0;CHECK(fstp()==1);}
 /* Unsupported next instruction leaves EIP at it. */
 {unsigned char p[]={0xd9,0xe8,0xd9,0xe2};CHECK(run(p,4)==1);CHECK(sc.eip==address(code)+2);CHECK(fstp()==1);}
 /* Hot batch bookkeeping must be identical to individual instructions. */
 {unsigned char p[]={0xd9,0xe8,0xd9,0xee,0xde,0xc1};
  ins(0xdb,0xe3);CHECK(run(p,sizeof(p))==1);
  CHECK(current->math387.used==0x80);CHECK(current->math387.top==7);
  CHECK(current->math387.tag==0x3fff);CHECK(current->math387.ip==address(code)+4);CHECK(current->math387.fop==0x6c1);
  CHECK(fstp()==1);CHECK(current->math387.tag==0xffff);}
 /* Cache must notice changed opcodes and changed memory operands, even at
  * exactly the same EIP. Reusing a plan across processes is legal only if
  * bytes match, and permissions/values are read from the current process. */
 {unsigned char p[]={0xd9,0xe8,0xd9,0xe8,0xde,0xc1};
  ins(0xdb,0xe3);CHECK(run(p,sizeof(p))==1);CHECK(fstp()==2);
  p[3]=0xee;CHECK(run(p,sizeof(p))==1);CHECK(fstp()==1);
  p[3]=0xe8;current=&proc2;ins(0xdb,0xe3);CHECK(run(p,sizeof(p))==1);CHECK(fstp()==2);current=&proc1;}
 {unsigned char p[]={0xdd,0x05,0,0,0,0};double v=1;unsigned a=address(data)+512;
  memcpy(p+2,&a,4);memcpy(data+512,&v,8);CHECK(run(p,6)==1);CHECK(fstp()==1);
  v=9;memcpy(data+512,&v,8);CHECK(run(p,6)==1);CHECK(fstp()==9);
  a+=8;memcpy(p+2,&a,4);v=3;memcpy(data+520,&v,8);CHECK(run(p,6)==1);CHECK(fstp()==3);}
 /* Unmasked pre-computation exceptions: preserve stack, defer until
  * FWAIT/next waiting operation, permit FNSTSW and FNCLEX. */
 {unsigned short cw=0x037b;unsigned char wait[]={0x9b};unsigned char next[]={0xd9,0xe8};
  ins(0xdb,0xe3);memcpy(data+64,&cw,2);memins(0xd9,0x2d,64);fld(1);fld(0);before=current->math387;
  ins(0xde,0xf9);CHECK((status()&0x8084)==0x8084);CHECK(current->math387.top==before.top);CHECK(current->math387.used==before.used);
  CHECK(run(wait,1)==-2);CHECK(sc.eip==address(code));CHECK(run(next,2)==-2);
  ins(0xdb,0xe2);CHECK((status()&0x8084)==0);CHECK(fstp()==0);CHECK(fstp()==1);
  cw=0x037e;memcpy(data+64,&cw,2);memins(0xd9,0x2d,64);fld(-1);before=current->math387;
  ins(0xd9,0xfa);CHECK((status()&0x8081)==0x8081);CHECK(current->math387.top==before.top);CHECK(run(wait,1)==-2);
  ins(0xdb,0xe2);CHECK(fstp()==-1);ins(0xdb,0xe3);
  /* Masked sticky exception becomes pending when FLDCW unmasks it. */
  fld(1);fld(0);ins(0xde,0xf9);cw=0x037b;memcpy(data+64,&cw,2);memins(0xd9,0x2d,64);CHECK((status()&0x8084)==0x8084);CHECK(run(wait,1)==-2);ins(0xdb,0xe3);
 }
 /* Pending post-computation exception and store suppression. */
 {unsigned short cw;unsigned char wait[]={0x9b};unsigned int sentinel=0x12345678,v;unsigned long long sig;
  ins(0xdb,0xe3);cw=0x035f;memcpy(data+64,&cw,2);memins(0xd9,0x2d,64);fld(1);fld(0x1p-70);ins(0xde,0xc1);
  CHECK((status()&0x82a0)==0x80a0);CHECK(run(wait,1)==-2);ins(0xdb,0xe2);CHECK(fstp()==1);
  for(int j=0;j<2;j++){
    ins(0xdb,0xe3);cw=j?0x036f:0x0377;memcpy(data+64,&cw,2);memins(0xd9,0x2d,64);fld(j?1e-100:1e100);before=current->math387;
    memcpy(data+80,&sentinel,4);memins(0xd9,0x1d,80);memcpy(&v,data+80,4);CHECK(v==sentinel);
    CHECK((status()&0x82b8)==(j?0x8090:0x8088));CHECK(current->math387.top==before.top&&current->math387.used==before.used);
    CHECK(run(wait,1)==-2);ins(0xdb,0xe2);CHECK(fstp()==(j?1e-100:1e100));
  }
  /* Exact wrapped multiplication: 2^16000 * 2^1000 -> 2^-7576;
   * exact tiny multiplication: 2^-16000 * 2^-1000 -> 2^7576. */
  for(int j=0;j<2;j++){
    unsigned short e;unsigned long long one=0x8000000000000000ULL;
    ins(0xdb,0xe3);cw=j?0x036f:0x0377;memcpy(data+64,&cw,2);memins(0xd9,0x2d,64);
    e=0x3fff+(j?-16000:16000);memcpy(data+80,&one,8);memcpy(data+88,&e,2);memins(0xdb,0x2d,80);
    e=0x3fff+(j?-1000:1000);memcpy(data+88,&e,2);memins(0xdb,0x2d,80);
    ins(0xde,0xc9);CHECK((status()&0x80b8)==(j?0x8090:0x8088));CHECK(run(wait,1)==-2);ins(0xdb,0xe2);
    memins(0xdb,0x3d,96);memcpy(&sig,data+96,8);memcpy(&e,data+104,2);CHECK(sig==one&&e==0x3fff+(j?7576:-7576));
  }ins(0xdb,0xe3);
 }
 /* Compare compiled stack plans against single-op execution for every TOP,
  * using different initial occupancy, overlapping physical slots and pop. */
 {unsigned char p[]={0xd9,0xe8,0xd9,0xc0,0xde,0xc1,0xd9,0xe8,0xde,0xc1,0xdd,0xd1};
  struct math387_state initial,batched,step;unsigned int base;
  for(unsigned t=0;t<8;t++)for(unsigned occ=0;occ<256;occ++){
   ins(0xdb,0xe3);initial=current->math387;initial.top=t;initial.used=occ;initial.tag=0xffff;
   for(unsigned slot=0;slot<8;slot++)if(occ&(1U<<slot)){initial.sig[slot]=0x8000000000000000ULL;initial.exp[slot]=0x3fff;initial.tag&=~(3U<<(slot*2));}
   current->math387=initial;CHECK(run(p,sizeof(p))==1);base=sc.eip-address(code);CHECK(base>0&&base<=sizeof(p)&&!(base&1));batched=current->math387;
   current->math387=initial;for(unsigned j=0;j<base;j+=2)ins(p[j],p[j+1]);step=current->math387;
   CHECK(batched.top==step.top&&batched.used==step.used&&batched.tag==step.tag&&batched.sw==step.sw);
   for(unsigned j=0;j<8;j++)if(step.used&(1U<<j))CHECK(batched.sig[j]==step.sig[j]&&batched.exp[j]==step.exp[j]);
  }ins(0xdb,0xe3);
 }
 /* Compare the 32-bit exact ALU fast path across all PC/RC choices. */
 {uint64_t rnd=0x40387;unsigned accepted=0;extFloat80_t a,b,z,ref;
  for(unsigned pc=0;pc<3;pc++)for(unsigned rc=0;rc<4;rc++){
   extF80_roundingPrecision=pc==0?32:pc==1?64:80;softfloat_roundingMode=rc;
   for(int j=0;j<4000;j++){
    int op=j%4==0?0:j%4==1?1:j%4==2?6:7;
    rnd=rnd*6364136223846793005ULL+1;
    a.signif=(rnd|0x8000000000000000ULL)&0xffffff0000000000ULL;
    b.signif=op==0?((rnd<<9)|0x8000000000000000ULL)&0xffffff0000000000ULL:0x8000000000000000ULL;
    if(op==7){a.signif=0x8000000000000000ULL;b.signif=(rnd|0x8000000000000000ULL)&0xffffff0000000000ULL;}
    a.signExp=(0x3fff+j%29-14)|((j&16)?0x8000:0);b.signExp=(0x3fff+j%19-9)|((j&16)?0x8000:0);
    if(test_hot(op,&a,&b,&z)){
     if(op==0)extF80M_add(&a,&b,&ref);else if(op==1)extF80M_mul(&a,&b,&ref);else if(op==6)extF80M_div(&a,&b,&ref);else extF80M_div(&b,&a,&ref);
     CHECK(z.signif==ref.signif&&z.signExp==ref.signExp);accepted++;
    }
   }
  }CHECK(accepted>30000);printf("%u 32-bit ALU/general exact fast paths compared with native reference\n",accepted);
 }
 /* Compiled exact inline path, checked against actual host arithmetic. */
 {uint64_t rnd=0x50387;unsigned accepted=0;extFloat80_t a,b,z,ref;
  for(unsigned pc=0;pc<3;pc++)for(unsigned rc=0;rc<4;rc++){
   extF80_roundingPrecision=pc==0?32:(pc==1?64:80);softfloat_roundingMode=rc;
   for(int j=0;j<5000;j++){
    int op=j%4==0?0:j%4==1?1:j%4==2?6:7;
    rnd=rnd*6364136223846793005ULL+1;
    a.signif=(rnd|0x8000000000000000ULL)&0xffffff0000000000ULL;
    b.signif=op==0?((rnd<<9)|0x8000000000000000ULL)&0xffffff0000000000ULL:0x8000000000000000ULL;
    if(op==7){a.signif=0x8000000000000000ULL;b.signif=(rnd|0x8000000000000000ULL)&0xffffff0000000000ULL;}
    a.signExp=0x3fff+j%29-14;b.signExp=0x3fff+j%19-9;
    if(op==0&&j%23==0){a.signif=0;a.signExp=0;}
    if(j%31==0)a.signExp|=0x8000;
    if(test_plan_exact(op,&a,&b,&z)){
     if(op==0)extF80M_add(&a,&b,&ref);else if(op==1)extF80M_mul(&a,&b,&ref);else if(op==6)extF80M_div(&a,&b,&ref);else extF80M_div(&b,&a,&ref);
     CHECK(z.signif==ref.signif&&z.signExp==ref.signExp);accepted++;
    }
   }
  }CHECK(accepted>30000);printf("%u new compiled positive exact paths compared with reference\n",accepted);
 }
#ifdef CONFIG_MATH_TRANSCENDENTAL
 /* Large finite argument range reduction, reference is native libm rather
  * than x87 ROM approximation. No claim of bit-exact transcendental parity. */
 for(int i=17;i<=62;i+=3){double v=ldexp(1.125,i);fld(v);ins(0xd9,0xfe);CHECK(fabs(fstp()-sin(v))<2e-14);fld(v);ins(0xd9,0xff);CHECK(fabs(fstp()-cos(v))<2e-14);}
#endif
 /* Native-reference special value cases, directly through emulation. */
 {static const struct {uint64_t in,first,second;unsigned short exp,fe,se,flags;} v[]={
 {0,0,0x8000000000000000ULL,0x8000,0x8000,0xffff,4},
 {0x8000000000000000ULL,0x8000000000000000ULL,0x8000000000000000ULL,0xffff,0xffff,0x7fff,0},
 {0xc000000000000123ULL,0xc000000000000123ULL,0xc000000000000123ULL,0x7fff,0x7fff,0x7fff,0},
 {0x8000000000000123ULL,0xc000000000000123ULL,0xc000000000000123ULL,0x7fff,0x7fff,0x7fff,1},
 {1,0x8000000000000000ULL,0x807a000000000000ULL,0,0x3fff,0xc00d,2},
 {0x8000000000000000ULL,0x8000000000000000ULL,0xfff8000000000000ULL,0,0x3fff,0xc00c,2}};
 for(unsigned j=0;j<sizeof(v)/sizeof(v[0]);j++){
    uint64_t sig;unsigned short e;ins(0xdb,0xe3);memcpy(data+80,&v[j].in,8);memcpy(data+88,&v[j].exp,2);memins(0xdb,0x2d,80);ins(0xd9,0xf4);CHECK((status()&0x3f)==v[j].flags);
    memins(0xdb,0x3d,96);memcpy(&sig,data+96,8);memcpy(&e,data+104,2);CHECK(sig==v[j].first&&e==v[j].fe);
    memins(0xdb,0x3d,96);memcpy(&sig,data+96,8);memcpy(&e,data+104,2);CHECK(sig==v[j].second&&e==v[j].se);
 }
 for(unsigned j=0;j<3;j++){
    uint64_t sig=j==0?1:j==1?0x8000000000000000ULL:0xc000000000000123ULL, expect;unsigned short e=j==0?0:0x7fff,ex;
    ins(0xdb,0xe3);fld(1);memcpy(data+80,&sig,8);memcpy(data+88,&e,2);memins(0xdb,0x2d,80);ins(0xd9,0xf8);
    CHECK((status()&0x3f)==(j==0?2:j==1?1:0));memins(0xdb,0x3d,96);memcpy(&expect,data+96,8);memcpy(&ex,data+104,2);
    CHECK(expect==(j==1?0xc000000000000000ULL:sig)&&ex==(j==1?0xffff:e));
 }
 {uint64_t sig=0x8000000000000000ULL;unsigned short e=0xffff;unsigned char indef[10]={0,0,0,0,0,0,0,0xc0,0xff,0xff};
    ins(0xdb,0xe3);memcpy(data+80,&sig,8);memcpy(data+88,&e,2);memins(0xdb,0x2d,80);memins(0xdf,0x35,96);CHECK((status()&1)&&!memcmp(data+96,indef,10));
    ins(0xdb,0xe3);memcpy(data+80,&sig,8);memins(0xdf,0x2d,80);memins(0xdf,0x3d,96);CHECK(!memcmp(data+80,data+96,8));CHECK((status()&0x3f)==0);
 }
 {uint64_t rng=0x60387;for(unsigned j=0;j<4096;j++){
    uint64_t out; rng=rng*6364136223846793005ULL+1;memcpy(data+80,&rng,8);memins(0xdf,0x2d,80);memins(0xdf,0x3d,96);memcpy(&out,data+96,8);CHECK(out==rng);
 }}ins(0xdb,0xe3);
 }
 /* Same 768 native binary80 references as guest, including C1 and sticky flags. */
 {static const struct {unsigned short cw,op,sw;uint64_t as;unsigned short ae;uint64_t bs;unsigned short be;uint64_t zs;unsigned short ze;} refs[]={
#include "oracle-host.inc"
 };
  for(unsigned j=0;j<sizeof(refs)/sizeof(refs[0]);j++){
   uint64_t sig;unsigned short e;unsigned char ops[]={0xc1,0xc9,0xe9,0xf9};
   ins(0xdb,0xe3);memcpy(data+64,&refs[j].cw,2);memins(0xd9,0x2d,64);
   memcpy(data+80,&refs[j].as,8);memcpy(data+88,&refs[j].ae,2);memins(0xdb,0x2d,80);
   memcpy(data+80,&refs[j].bs,8);memcpy(data+88,&refs[j].be,2);memins(0xdb,0x2d,80);
   ins(0xde,ops[refs[j].op]);unsigned sw=status()&0x23f;
   if(sw!=refs[j].sw)fprintf(stderr,"oracle case %u status %x expected %x\n",j,sw,refs[j].sw);
   CHECK(sw==refs[j].sw);
   memins(0xdb,0x3d,96);memcpy(&sig,data+96,8);memcpy(&e,data+104,2);
   if(sig!=refs[j].zs||e!=refs[j].ze)fprintf(stderr,"oracle case %u result mismatch\n",j);
   CHECK(sig==refs[j].zs&&e==refs[j].ze);
  }ins(0xdb,0xe3);printf("768 native binary80 arithmetic/status oracle cases passed\n");
 }
 /* Same 768 native binary80 references as guest, including C1 and sticky flags. */
 {static const struct {unsigned short cw,op,sw;uint64_t as;unsigned short ae;uint64_t bs;unsigned short be;uint64_t zs;unsigned short ze;} refs[]={
#include "nan-host.inc"
 };
  for(unsigned j=0;j<sizeof(refs)/sizeof(refs[0]);j++){
   uint64_t sig;unsigned short e;unsigned char ops[]={0xc1,0xc9,0xe9,0xf9};
   ins(0xdb,0xe3);memcpy(data+64,&refs[j].cw,2);memins(0xd9,0x2d,64);
   memcpy(data+80,&refs[j].as,8);memcpy(data+88,&refs[j].ae,2);memins(0xdb,0x2d,80);
   memcpy(data+80,&refs[j].bs,8);memcpy(data+88,&refs[j].be,2);memins(0xdb,0x2d,80);
   ins(0xde,ops[refs[j].op]);unsigned sw=status()&0x23f;
   if(sw!=refs[j].sw)fprintf(stderr,"nan case %u status %x expected %x\n",j,sw,refs[j].sw);
   CHECK(sw==refs[j].sw);
   memins(0xdb,0x3d,96);memcpy(&sig,data+96,8);memcpy(&e,data+104,2);
   if(sig!=refs[j].zs||e!=refs[j].ze)fprintf(stderr,"nan case %u result mismatch\n",j);
   CHECK(sig==refs[j].zs&&e==refs[j].ze);
  }ins(0xdb,0xe3);printf("576 native special-value arithmetic/status nan cases passed\n");
 }
 /* Same 768 native binary80 references as guest, including C1 and sticky flags. */
 {static const struct {unsigned short cw,op,sw;uint64_t as;unsigned short ae;uint64_t bs;unsigned short be;uint64_t zs;unsigned short ze;} refs[]={
#include "edge-host.inc"
 };
  for(unsigned j=0;j<sizeof(refs)/sizeof(refs[0]);j++){
   uint64_t sig;unsigned short e;unsigned char ops[]={0xc1,0xc9,0xe9,0xf9};
   ins(0xdb,0xe3);memcpy(data+64,&refs[j].cw,2);memins(0xd9,0x2d,64);
   memcpy(data+80,&refs[j].as,8);memcpy(data+88,&refs[j].ae,2);memins(0xdb,0x2d,80);
   memcpy(data+80,&refs[j].bs,8);memcpy(data+88,&refs[j].be,2);memins(0xdb,0x2d,80);
   ins(0xde,ops[refs[j].op]);unsigned sw=status()&0x23f;
   if(sw!=refs[j].sw)fprintf(stderr,"edge case %u status %x expected %x\n",j,sw,refs[j].sw);
   CHECK(sw==refs[j].sw);
   memins(0xdb,0x3d,96);memcpy(&sig,data+96,8);memcpy(&e,data+104,2);
   if(sig!=refs[j].zs||e!=refs[j].ze)fprintf(stderr,"edge case %u result mismatch\n",j);
   CHECK(sig==refs[j].zs&&e==refs[j].ze);
  }ins(0xdb,0xe3);printf("768 native boundary arithmetic/status edge cases passed\n");
 }
#ifdef CONFIG_MATH_TRANSCENDENTAL
 {uint64_t sigs[]={0,0x8000000000000000ULL,0xc000000000000123ULL,0x8000000000000123ULL};unsigned short exps[]={0x8000,0x7fff,0x7fff,0x7fff};
  for(int j=0;j<4;j++){
   ins(0xdb,0xe3);memcpy(data+80,&sigs[j],8);memcpy(data+88,&exps[j],2);memins(0xdb,0x2d,80);ins(0xd9,0xfb);
   CHECK((status()&0x3c3f)==(j==1||j==3?0x3001:0x3000));
   memins(0xdb,0x3d,96);uint64_t out;unsigned short e;memcpy(&out,data+96,8);memcpy(&e,data+104,2);
   CHECK(out==(j==0?0x8000000000000000ULL:j==1?0xc000000000000000ULL:0xc000000000000123ULL));CHECK(e==(j==0?0x3fff:j==1?0xffff:0x7fff));
   memins(0xdb,0x3d,96);memcpy(&out,data+96,8);memcpy(&e,data+104,2);
   CHECK(out==(j==0?0:j==1?0xc000000000000000ULL:0xc000000000000123ULL));CHECK(e==(j==0?0x8000:j==1?0xffff:0x7fff));
  }ins(0xdb,0xe3);
 }
#endif
 #ifndef CONFIG_MATH_NO_BRIDGE
 /* General integer bridge: compare all branch conditions and INC/DEC flags
  * against a native integer instruction, then run an unchanged x87 loop. */
 {extern int test_bridge(struct sigcontext *);unsigned vals[]={0,1,15,16,127,128,0x7fffffff,0x80000000,0xffffffff,0xfffffffe};
  for(int dec=0;dec<2;dec++)for(unsigned j=0;j<sizeof(vals)/sizeof(vals[0]);j++)for(int carry=0;carry<2;carry++)for(int cc=0;cc<16;cc++){
    unsigned int v=vals[j],z=v,f,fl;unsigned long native;
    if(dec)__asm__ volatile("decl %0; pushfq; popq %1":"+r"(z),"=r"(native)::"cc");
    else __asm__ volatile("incl %0; pushfq; popq %1":"+r"(z),"=r"(native)::"cc");
    f=((unsigned)native&0x8d4U)|carry;fl=f|0x202;
    int take;switch(cc>>1){case 0:take=!!(f&0x800);break;case 1:take=!!(f&1);break;case 2:take=!!(f&0x40);break;case 3:take=!!(f&0x41);break;case 4:take=!!(f&0x80);break;case 5:take=!!(f&4);break;case 6:take=!!(f&0x80)!=!!(f&0x800);break;default:take=!!(f&0x40)||(!!(f&0x80)!=!!(f&0x800));break;}
    take^=cc&1;memset(code,0x90,sizeof(code));code[0]=dec?0x49:0x41;code[1]=0x70+cc;code[2]=5;code[3]=code[8]=0xd9;code[4]=code[9]=0xe8;
    sc.eip=address(code);sc.ecx=v;sc.eflags=0x202|carry;
    CHECK(test_bridge(&sc)==1);CHECK((unsigned)sc.ecx==z);CHECK((sc.eflags&0x8d5)==(fl&0x8d5));CHECK(sc.eip==address(code)+(take?8:3));
    sc.eip=address(code);sc.ecx=v;sc.eflags=0x302|carry;CHECK(test_bridge(&sc)==0);CHECK((unsigned)sc.ecx==v);
  }
  sc.eflags=0x202;ins(0xdb,0xe3);ins(0xd9,0xee);
  {unsigned char p[]={0xd9,0xe8,0xdd,0x05,0,0,0,0,0xdc,0xc9,0xdd,0xd8,0xdc,0x35,0,0,0,0,0xde,0xc1,0x49,0x75,0xe9};
   double eight=8,four=4;unsigned a=address(data)+256,b=a+8,entries=0;
   memcpy(data+256,&eight,8);memcpy(data+264,&four,8);memcpy(p+4,&a,4);memcpy(p+14,&b,4);
   memset(code,0x90,sizeof(code));memcpy(code,p,sizeof(p));sc.eip=address(code);sc.ecx=1000;
   while(sc.ecx>0){CHECK(++entries<=1000);CHECK(math387_emulate(&sc)==1);
     if(sc.eip==address(code)+20){sc.ecx--;if(sc.ecx)sc.eip=address(code);else sc.eip+=3;}
   }CHECK(fstp()==2000);CHECK(entries<=350);printf("1000 loop iterations: %u emulation entries (previously 1000)\n",entries);
  }sc.eflags=0;ins(0xdb,0xe3);
 }
 #endif
 printf("%d decoder, memory and state checks passed (host mock)\n",checks);return 0;
}
