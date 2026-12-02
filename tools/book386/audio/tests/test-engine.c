#define HOST
#define main midiplay_main
#include "../src/midiplay.c"
#undef main
#include <assert.h>
int main(void){unsigned i,q,r=0,f;
 check=1;ppqn=480;assert(scale(480,500000,&r,&q)&&q==500000&&r==0);
 assert(scale(1,500000,&r,&q)&&q==1041&&r==320);assert(scale(479,500000,&r,&q)&&q==498959&&r==0);
 for(i=0;i<16;i++){ch[i].vol=100;ch[i].expr=127;ch[i].pan=64;ch[i].bend=8192;ch[i].range=2;}
 on(0,69,100);flush();f=regs[0xa0]|((regs[0xb0]&3)<<8);assert(f>=579&&f<=581);assert(((regs[0xb0]>>2)&7)==4);
 assert(regs[0xb0]&32);assert((regs[0xc0]&0x30)==0x30);
 ctl(0,10,0);flush();assert((regs[0xc0]&0x30)==0x10);
 ctl(0,64,127);release(0,69);flush();assert(regs[0xb0]&32);ctl(0,64,0);flush();assert(!(regs[0xb0]&32));
 for(i=0;i<18;i++)on(0,40+i,100);
 flush();assert(peak==18);assert(regs[0x1b8]&32);
 on(0,70,100);flush();assert(steals==1);assert(voice[0].note==70);
 ch[0].bend=16383;frequency(0,1);flush();assert(regs[0xb0]&32);
 ctl(0,120,0);flush();for(i=0;i<18;i++)assert(!(regs[creg(i,0xb0)]&32));
 assert(!failed);puts("PASS: tempo remainder, A440 tuning, stereo, sustain, both banks, 18 voices, stealing and all-sound-off");return 0;}
