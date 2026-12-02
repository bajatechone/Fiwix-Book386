/* Fiwix Covox raw unsigned 8-bit mono playback and guest smoke test. MIT. */
#include "../../../include/fiwix/covox.h"
static int sys(int n,int a,int b,int c){int r;__asm__ volatile("int $0x80":"=a"(r):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");return r;}
static void say(const char *s){int n=0;while(s[n])n++;sys(4,1,(int)s,n);}
static void number(unsigned int n){char b[11];int i=11;do{b[--i]='0'+n%10;n/=10;}while(n);sys(4,1,(int)(b+i),11-i);}
static unsigned int parse(const char *s){unsigned int n=0;while(*s>='0'&&*s<='9'&&n<100000)n=n*10+*s++-'0';return *s?0:n;}
static int fd, started;
static unsigned int total, writes, waits, short_writes, retry_writes;
#ifdef COVOX_TEST
static unsigned char buffer[COVOX_CHUNK];
#else
static unsigned char buffer[COVOX_CHUNK*4];
static int wav_read(int f,unsigned char *p,unsigned n){return sys(3,f,(int)p,n);}
#include "covox-wav.inc"
#endif
static int io(int cmd,int arg){return sys(54,fd,cmd,arg);}
static int start(void){if(started)return 0;if(io(COVOX_START,0))return -1;started=1;return 0;}
static int wait_space(void){if(start())return -1;waits++;return io(COVOX_WAIT,0);}
static int feed(const unsigned char *p,unsigned int n){
 int r;
 while(n){
  writes++;r=sys(4,fd,(int)p,n);
  if(r==-11){retry_writes++;if(wait_space())return -1;continue;}
  if(r<=0||(unsigned int)r>n)return -1;
  p+=r;n-=r;total+=r;
  /* Defensive: also avoid tiny-write spinning on a C2 kernel. */
  if(n){short_writes++;if(wait_space())return -1;}
 }
 return 0;
}
static int drain(void){if(!total)return 0;if(start()||io(COVOX_END,0)||io(COVOX_DRAIN,0))return -1;return io(COVOX_QUEUED,0)||io(COVOX_PLAYED,0)!=(int)total?-1:0;}
static int run(unsigned int argc,char **argv){unsigned int rate=4096;int in=-1,rc=1,n,i;int under=0,played=0,ticks=0,irqs=0,fast=1,trace=0,pit=0,divisor=0;
#ifdef COVOX_TEST
 unsigned int tone_seconds=1;
#else
 int wav=0;struct wav_info wi;
#endif
 while(argc>1 && argv[1][0]=='-' && argv[1][1] && !argv[1][2]){
  if(argv[1][1]=='g')fast=0;
  else if(argv[1][1]=='j')trace=1;
  else if(argv[1][1]=='p')pit=1;
#ifdef COVOX_TEST
  else if(argv[1][1]=='s')tone_seconds=4;
#else
  else if(argv[1][1]=='w')wav=1;
#endif
  else break;
  argv++;argc--;
 }
 if(pit&&(!fast||trace)){say("PIT playback cannot use generic or trace options.\n");return 2;}
 if(trace&&!fast){say("Generic IRQ8 plus tracing disabled after C4 reboot; use -j alone.\n");return 2;}
#ifdef COVOX_TEST
 if(argc>2){say("Usage: covoxtest [-g] [-j] [-p] [-s] [RATE]\n");return 2;}if(argc==2)rate=parse(argv[1]);
#else
 if((wav&&argc!=2)||(!wav&&argc!=3)){say("Usage: covoxplay [-g] [-j] [-p] RATE file.raw (unsigned 8-bit mono)\n       covoxplay [-p] -w file.wav (PCM 8/16-bit mono/stereo)\n");return 2;}
 in=sys(5,(int)argv[wav?1:2],0,0);if(in<0){say("Cannot open input\n");return 2;}
 if(wav){if(wav_header(in,&wi)){say("Invalid or unsupported PCM WAV\n");sys(6,in,0,0);return 2;}rate=wi.rate;}else rate=parse(argv[1]);
#endif
 if(rate!=2048&&rate!=4096&&rate!=8192&&(!pit||(rate!=11025&&rate!=16000&&rate!=22050&&rate!=32000&&rate!=44100))){say("RTC rates: 2048, 4096, 8192; -p PIT adds 11025, 16000, 22050, 32000, 44100 (last two experimental)\n");return 2;}
 fd=sys(5,(int)"/dev/covox",1,0);if(fd<0){say("Cannot open /dev/covox (root and node required)\n");return 2;}
#ifdef COVOX_TEST
 if(sys(5,(int)"/dev/covox",1,0)!=-16||io(COVOX_RATE,12345)!=-22||io(COVOX_START,0)!=-22){say("FAIL: exclusivity/rate/empty start\n");goto done;}
#endif
 if(io(COVOX_FAST,fast)||(trace && io(COVOX_TRACE,1))||(pit && io(COVOX_CLOCK,1))||io(COVOX_RATE,rate)!=(int)rate)goto done;
 if(pit&&(divisor=io(COVOX_DIVISOR,0))<=0)goto done;
 say("Covox PCM at ");number(rate);say(" Hz; C6 ");say(pit?"experimental fast IRQ0\n":fast?"fast IRQ8\n":"generic IRQ8\n");if(pit){say("PIT divisor: ");number(divisor);say("; actual integer rate: ");number(1193182U/divisor);say(" Hz\n");}if(trace)say("PIT phase trace enabled (adds per-sample I/O)\n");
#ifdef COVOX_TEST
 /* Two 1-second triangle tones at 440/660 Hz, no FPU. */
 {unsigned int phase=0,j,k;for(j=0;j<2;j++){unsigned int step=(j?660U:440U)*65536U/rate;for(k=0;k<rate*tone_seconds;k+=sizeof(buffer)){unsigned int len=rate*tone_seconds-k;if(len>sizeof(buffer))len=sizeof(buffer);for(i=0;i<(int)len;i++){unsigned int x=(phase>>8)&255;buffer[i]=64+((x<128?x:255-x));phase=(phase+step)&65535;}if(feed(buffer,len))goto done;}}}
#else
 if(wav){while(wi.remaining){unsigned int len=COVOX_CHUNK*wi.frame;if(len>wi.remaining)len=wi.remaining;if(wav_exact(in,buffer,len))goto done;wi.remaining-=len;if(feed(buffer,wav_convert(buffer,len,&wi)))goto done;}}
 else{while((n=sys(3,in,(int)buffer,COVOX_CHUNK))>0)if(feed(buffer,n))goto done;if(n<0)goto done;}
#endif
 if(drain())goto done;
 played=io(COVOX_PLAYED,0);under=io(COVOX_UNDERRUN,0);ticks=io(COVOX_ELAPSED,0);irqs=io(COVOX_IRQS,0);
 if(played<0||under<0||ticks<0||irqs<0)goto done;
 if(io(COVOX_STOP,0)||io(COVOX_RUNNING,0)||io(COVOX_QUEUED,0))goto done;
 say("Bytes submitted: ");number(total);say("\nSamples played: ");number(played);say("; underrun samples: ");number(under);say(pit?"\nAudio IRQ0 count: ":"\nIRQ8 count: ");number(irqs);say("; elapsed PIT ticks (100 Hz): ");number(ticks);say("\nExpected PCM duration seconds (rounded down): ");number(total/rate);say("\nWrite calls: ");number(writes);say("; wait calls: ");number(waits);say("; short writes: ");number(short_writes);say("; EAGAIN retries: ");number(retry_writes);say("\n");
 if(trace){int gaps=io(COVOX_GAPS,0),min=io(COVOX_MIN_GAP,0),max=io(COVOX_MAX_GAP,0),late=io(COVOX_LATE_GAPS,0),shortgap=io(COVOX_SHORT_GAPS,0);
  if(gaps<0||min<0||max<0||late<0||shortgap<0)goto done;
  say("PIT phase gaps: ");number(gaps);say("; min/max PIT clocks: ");number(min);say("/");number(max);say("; nominal: ");number(1193182U/rate);say("\nGaps >150% nominal: ");number(late);say("; gaps <50% nominal: ");number(shortgap);say("\n");
 }
 rc=0;
 done:sys(6,fd,0,0);if(in>=0)sys(6,in,0,0);
#ifdef COVOX_TEST
 if(!rc){
  /* Let the PIT tail finish at the next logical tick, then test close
   * during actual playback on the selected clock, not just an armed stream. */
  int delay[2]={0,20000000};
  if(pit&&sys(162,(int)delay,0,0))return 3;
  fd=sys(5,(int)"/dev/covox",1,0);if(fd<0)return 3;
  if(io(COVOX_PLAYED,0)||(pit&&(io(COVOX_CLOCK,1)||io(COVOX_RATE,rate)!=(int)rate))||sys(4,fd,(int)buffer,sizeof(buffer))!=(int)sizeof(buffer)||io(COVOX_START,0)){
   sys(6,fd,0,0);return 3;
  }
  if(pit&&(sys(162,(int)delay,0,0)||io(COVOX_PLAYED,0)<=0)){sys(6,fd,0,0);return 3;}
  sys(6,fd,0,0);
  if(pit&&sys(162,(int)delay,0,0))return 3;
  fd=sys(5,(int)"/dev/covox",1,0);if(fd<0)return 3;sys(6,fd,0,0);
  say("PASS: sample count, exclusivity, stop and active close/reopen; verify audible tones.\n");
 }
#endif
 if(rc){say("FAIL: stream did not progress or ioctl/write failed; bytes submitted: ");number(total);say("\n");}return rc;}
void entry(unsigned int *sp){sys(1,run(sp[0],(char **)(sp+1)),0,0);for(;;){}}
