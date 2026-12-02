#define HOST
#define main midiplay_main
#include "../src/midiplay.c"
#undef main
#include <assert.h>
#include <string.h>
static void verify(unsigned i,const Patch*p){
 assert(regs[oreg(i,0x20,0)]==p->m&&regs[oreg(i,0x20,1)]==p->c);
 assert(regs[oreg(i,0x60,0)]==p->ma&&regs[oreg(i,0x60,1)]==p->ca);
 assert(regs[oreg(i,0x80,0)]==p->ms&&regs[oreg(i,0x80,1)]==p->cs);
 assert(regs[oreg(i,0xe0,0)]==p->mw&&regs[oreg(i,0xe0,1)]==p->cw);
 assert((regs[creg(i,0xc0)]&15)==p->fb);
 assert((regs[oreg(i,0x40,1)]&63)<63);
 assert(regs[creg(i,0xb0)]&32);
}
int main(void){unsigned i,j;
 check=1;
 for(i=0;i<16;i++){ch[i].vol=127;ch[i].expr=127;ch[i].pan=64;ch[i].bend=8192;ch[i].range=2;}
 for(i=0;i<GM_PROGRAMS;i++){
  for(j=0;j<i;j++)assert(memcmp(&patch[i],&patch[j],sizeof(Patch)));
  ch[0].prog=i;on(0,60,127);flush();assert(voice[0].patchid==i);verify(0,&patch[i]);
  ctl(0,7,0);flush();assert((regs[oreg(0,0x40,1)]&63)==63);ctl(0,7,127);
  /* Program changes do not alter already sounding patches. */
  ch[0].prog=(i+1)%128;assert(vp(&voice[0])==&patch[i]);off(0,1);flush();
 }
 for(i=0;i<GM_DRUMS;i++){
  for(j=0;j<i;j++)assert(drum_pitch[i]!=drum_pitch[j]||memcmp(&drum[i],&drum[j],sizeof(Patch)));
  on(9,i+GM_DRUM_FIRST,127);flush();assert(voice[0].patchid==GM_PROGRAMS+i&&voice[0].pitch==drum_pitch[i]);verify(0,&drum[i]);
  ctl(9,64,127);release(9,i+GM_DRUM_FIRST);flush();assert(!voice[0].live);
 }
 assert(programs_used==128&&drums_used==47);on(9,0,127);assert(voice[0].patchid==GM_PROGRAMS);off(0,1);on(9,127,127);assert(voice[0].patchid==GM_PROGRAMS+GM_DRUMS-1);off(0,1);flush();
 assert(!failed);puts("PASS: 128 distinct melodic register patches, 47 distinct drum patch/pitch pairs, correct mapping, volume mute, sustained program isolation, drum release and out-of-range fallback");return 0;
}
