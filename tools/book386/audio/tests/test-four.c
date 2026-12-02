#define HOST
#define main midiplay_main
#include "../src/midiplay.c"
#undef main
#include <assert.h>
static void invariant(void){unsigned i,live=0,n4=0;flush();assert(!failed);assert(regs[0x104]==pairmask);
 for(i=0;i<18;i++){unsigned p=primary(i),b=pairbit(i);if(voice[i].live){live++;n4+=voice[i].four;assert(regs[creg(i,0xb0)]&32);if(voice[i].four){assert(i==p&&b&&(pairmask&b));assert(!voice[i+3].live);assert(!(regs[creg(i+3,0xb0)]&32));}else assert(!(pairmask&b));}else assert(!(regs[creg(i,0xb0)]&32));}
 assert(live+n4<=18&&n4<=four_limit);}
static void alloff(void){unsigned i;for(i=0;i<18;i++)off(i,1);for(i=0;i<6;i++)clearpair(pairs[i]);invariant();assert(!pairmask);}
int main(void){unsigned i,j,k,m,algseen=0;u32 r=12345;check=1;four_limit=6;
 for(i=0;i<16;i++){ch[i].vol=127;ch[i].expr=127;ch[i].pan=64;ch[i].bend=8192;ch[i].range=2;}
 /* Every program, every carrier mask, stereo route and pair reconfiguration. */
 for(i=0;i<128;i++){const FourPatch*f=&fourbank[i];ch[0].prog=i;on(0,69,127);invariant();assert(voice[0].four);algseen|=1<<f->alg;
 assert((regs[0xc0]&1)==(f->alg>>1)&&(regs[0xc3]&1)==(f->alg&1));
 assert(regs[0x20]==f->a.m&&regs[0x23]==f->a.c&&regs[0x28]==f->b.m&&regs[0x2b]==f->b.c);
 ctl(0,7,0);flush();m=carriers(f->alg);for(j=0;j<4;j++)if(m&(1<<j))assert((regs[oreg(j<2?0:3,0x40,j%2)]&63)==63);
 ctl(0,7,127);ctl(0,10,127);flush();assert((regs[0xc0]&0x30)==0x20&&(regs[0xc3]&0x30)==0x20);
 ctl(0,64,127);release(0,69);invariant();assert(voice[0].live);ctl(0,64,0);invariant();assert(!voice[0].live&&voice[0].tail);
 ctl(0,120,0);flush();assert(!voice[0].tail);for(j=0;j<4;j++)assert((regs[oreg(j<2?0:3,0x40,j%2)]&63)==63);
 alloff();}assert(algseen==15);
 for(i=0;i<6;i++){on(0,60+i,100);invariant();}assert(pairmask==63&&peak_four==6);
 for(i=0;i<6;i++){on(9,35+i,100);invariant();}assert(peak_slots==18);
 on(0,90,100);invariant();assert(steals==1);alloff();
 /* Paired release and reuse as two-op, with another pair still active. */
 on(0,60,100);on(0,61,100);release(0,60);invariant();four_limit=1;
 for(i=0;i<16;i++){on(9,35+i,100);invariant();}assert(voice[1].live&&voice[1].four);assert(pairmask==2);alloff();
 four_limit=4;
 for(k=0;k<50000;k++){r=r*1664525U+1013904223U;i=(r>>16)%16;j=(r>>8)%128;switch(r&7){case 0:case 1:case 2:on(i,j,100);break;case 3:release(i,j);break;case 4:ctl(i,64,(r>>24)&127);break;case 5:ctl(i,120,0);break;case 6:ctl(i,7,(r>>24)&127);break;case 7:ch[i].prog=j;break;}invariant();}
 alloff();puts("PASS: 128 four-op variants, all algorithms/carrier masks, paired pitch/key/pan, six pairs, fallback/stealing, tail reuse, 50,000 mixed operations");return 0;}
