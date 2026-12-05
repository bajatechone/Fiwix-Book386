/* Fiwix Covox raw unsigned 8-bit mono playback and guest smoke test. MIT. */
#include "../../../include/fiwix/covox.h"
#ifdef COVOX_HOST_TEST
static int sys(int n,long a,long b,long c);
#else
static int sys(int n,long a,long b,long c){int r;__asm__ volatile("int $0x80":"=a"(r):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");return r;}
#endif
static void say(const char *s){int n=0;while(s[n])n++;sys(4,1,(long)s,n);}
static void number(unsigned int n){char b[11];int i=11;do{b[--i]='0'+n%10;n/=10;}while(n);sys(4,1,(long)(b+i),11-i);}
static unsigned int parse(const char *s){unsigned int n=0;while(*s>='0'&&*s<='9'&&n<100000)n=n*10+*s++-'0';return *s?0:n;}
static int fd=-1, started, progress;
static unsigned int checksum;
#ifndef COVOX_TEST
static int offline, sparse;
#endif
static unsigned int total, writes, waits, short_writes, retry_writes;
#ifdef COVOX_TEST
static unsigned char buffer[COVOX_CHUNK];
#else
#define COVOX_WAV_READ_AHEAD (4 * COVOX_CHUNK)
static unsigned char buffer[COVOX_WAV_READ_AHEAD];
static unsigned char staging[COVOX_CHUNK];
static unsigned int staged;
static int wav_read(int f,unsigned char *p,unsigned n){return sys(3,f,(long)p,n);}
#include "covox-wav.inc"
#include "covox-resample.inc"
#endif
static int io(int cmd,int arg){return sys(54,fd,cmd,arg);}
static int start(void){if(started)return 0;if(io(COVOX_START,0))return -1;started=1;return 0;}
static int wait_space(void){if(start())return -1;waits++;return io(COVOX_WAIT,0);}
static int feed(const unsigned char *p,unsigned int n){
 int r;
#ifndef COVOX_TEST
 if(offline){unsigned i;for(i=0;i<n;i++)checksum+=p[i];total+=n;return 0;}
#endif
 while(n){
  writes++;r=sys(4,fd,(long)p,n>COVOX_CHUNK?COVOX_CHUNK:n);
  if(r==-11){retry_writes++;if(wait_space())return -1;continue;}
  if(r<=0||(unsigned int)r>n)return -1;
  p+=r;n-=r;total+=r;
  /* Defensive: also avoid tiny-write spinning on a C2 kernel. */
  if(n){short_writes++;if(wait_space())return -1;}
 }
 return 0;
}
#ifndef COVOX_TEST
/* Coalesce converted data into full bounded writes, prefill before START. */
static int stage(const unsigned char *p,unsigned n){
 while(n){unsigned k=COVOX_CHUNK-staged,i;if(k>n)k=n;for(i=0;i<k;i++)staging[staged+i]=p[i];staged+=k;p+=k;n-=k;
  if(staged==COVOX_CHUNK){if(feed(staging,staged))return -1;staged=0;}
 }return 0;
}
static void mark(const char *s,unsigned n){if(progress){say(s);number(n);say("\n");}}

/* Read ahead in the player so the cache and ATA path keep their usual
 * ownership rules. Always convert and queue in the original chunk sizes. */
static int play_wav(int in, struct wav_info *wi, struct resampler *rs,
                    unsigned int read_size, unsigned int *frames)
{
 while(wi->remaining){
  unsigned int bytes=wi->remaining<read_size?wi->remaining:read_size;
  unsigned int offset=0;
  if(sparse && !(*frames & 262143U)){
   say("READ begin at frame ");number(*frames);say("\n");
  }
  mark("READ begin at frame ",*frames);
  if(wav_exact(in,buffer,bytes)){
   say("READ failure at frame ");number(*frames);say("\n");
   return -1;
  }
  mark("READ complete at frame ",*frames);
  wi->remaining-=bytes;
  while(offset<bytes){
   unsigned int len=bytes-offset;
   unsigned int out;
   if(len>COVOX_CHUNK)len=COVOX_CHUNK;
   *frames+=len/wi->frame;
   out=rs_block(buffer+offset,len,wi,rs);
   mark("CONVERT complete at frame ",*frames);
   if(stage(buffer+offset,out)){
    say("FEED failure at frame ");number(*frames);say("\n");
    return -1;
   }
   mark("FEED complete at frame ",*frames);
   offset+=len;
  }
 }
 if(staged&&feed(staging,staged))return -1;
 staged=0;
 return 0;
}
#endif
static int drain(void){if(!total)return 0;if(start()||io(COVOX_END,0)||io(COVOX_DRAIN,0))return -1;return io(COVOX_QUEUED,0)||io(COVOX_PLAYED,0)!=(int)total?-1:0;}
static int run(unsigned int argc,char **argv){unsigned int rate=8192;int in=-1,rc=1,n,i;int under=0,played=0,ticks=0,irqs=0,fast=1,trace=0,pit=0,divisor=0,pio=0,pio_trace=0;
#ifdef COVOX_TEST
 unsigned int tone_seconds=1;rate=4096;
#else
 int wav=0, native=0, experimental=0, dither=0, explicit_rate=0, read_ahead=0; unsigned int output=8192, volume=100;struct wav_info wi;struct resampler rs; unsigned int frames=0;
#endif
 while(argc>1 && argv[1][0]=='-' && argv[1][1] && !argv[1][2]){
  if(argv[1][1]=='g')fast=0;
  else if(argv[1][1]=='j')trace=1;
  else if(argv[1][1]=='p')pit=1;
  else if(argv[1][1]=='i')pio=1;
  else if(argv[1][1]=='a')pio=2;
  else if(argv[1][1]=='k')pio=COVOX_PIO_COMPACT;
  else if(argv[1][1]=='D')pio_trace=1;
#ifdef COVOX_TEST
  else if(argv[1][1]=='s')tone_seconds=4;
#else
  else if(argv[1][1]=='w')wav=1;
  else if(argv[1][1]=='R')read_ahead=1;
  else if(argv[1][1]=='b')offline=1;
  else if(argv[1][1]=='t')progress=1;
  else if(argv[1][1]=='l')sparse=1;
  else if(argv[1][1]=='n')native=1;
  else if(argv[1][1]=='x')experimental=1;
  else if(argv[1][1]=='d')dither=1;
  else if(argv[1][1]=='r'||argv[1][1]=='v'){
   int opt=argv[1][1];unsigned int val;
   if(argc<3||!argv[2][0])return 2;
   val=parse(argv[2]);if(opt=='r'){if(!val)return 2;output=val;explicit_rate=1;}else{
    if(val>100||(!val&&(argv[2][0]!='0'||argv[2][1])))return 2;volume=val;}
   argv++;argc--;
  }
#endif
  else break;
  argv++;argc--;
 }
 if(pit&&(!fast||trace)){say("PIT playback cannot use generic or trace options.\n");return 2;}
 if(pio&&!fast){say("-i requires fast playback.\n");return 2;}
 if(trace&&!fast){say("Generic IRQ8 plus tracing disabled after C4 reboot; use -j alone.\n");return 2;}
#ifdef COVOX_TEST
 if(argc>2){say("Usage: covoxtest [-g] [-j] [-p] [-i|-a|-k] [-D] [-s] [RATE]\n");return 2;}if(argc==2)rate=parse(argv[1]);
#else
 if((wav&&argc!=2)||(!wav&&argc!=3)){say("Usage: covoxplay [-p] [-i|-a|-k] [-D] [-x] RATE file.raw (unsigned 8-bit mono)\n       covoxplay [-p] [-i|-a|-k] [-D] [-R] [-r RATE|-n] [-x] [-d] [-v 0..100] -w file.wav\n       WAV defaults to 8192 Hz; -n uses source rate; -x enables >22050.\n       -R enables bounded WAV read-ahead; -k and -D require PIT playback.\n       -b decodes without opening DAC; -t prints per-block progress; -l prints sparse progress.\n");return 2;}
 if(read_ahead&&!wav){say("-R requires WAV input.\n");return 2;}
 in=sys(5,(long)argv[wav?1:2],0,0);if(in<0){say("Cannot open input\n");return 2;}
 if(wav){if(wav_header(in,&wi)){say("Invalid or unsupported PCM WAV\n");sys(6,in,0,0);return 2;}if(native&&explicit_rate){say("Choose -n or -r, not both.\n");return 2;}
  rate=native?wi.rate:output;
  if(!native&&!explicit_rate&&wi.rate<8192&&(wi.rate==2048||wi.rate==4096))rate=wi.rate;
  if(rate>wi.rate){say("Upsampling is not supported; choose a lower rate.\n");return 2;}
  if(rate>8192&&!pit){if(!fast||trace){say("Higher output requires PIT; incompatible IRQ8 options.\n");return 2;}pit=1;}
  rs.in_rate=wi.rate;rs.out_rate=rate;rs.filled=rs.sum=0;rs.volume=volume;rs.dither=dither;rs.rng=0xa341316cU;
 }else{rate=parse(argv[1]);if(native||explicit_rate||dither||volume!=100){say("Conversion options require WAV input.\n");return 2;}}
 if(rate>22050&&!experimental){say("Above 22050 Hz requires explicit -x experimental opt-in.\n");return 2;}
#endif
 if((pio==COVOX_PIO_COMPACT||pio_trace)&&!pit){
  say("-k and -D require PIT playback.\n");
  if(in>=0)sys(6,in,0,0);
  return 2;
 }
 if(pio&&!fast){say("-i requires fast playback.\n");return 2;}
 if(rate!=2048&&rate!=4096&&rate!=8192&&(!pit||(rate!=11025&&rate!=16000&&rate!=22050&&rate!=32000&&rate!=44100))){say("RTC rates: 2048, 4096, 8192; -p PIT adds 11025, 16000, 22050, 32000, 44100 (last two experimental)\n");return 2;}
 #ifndef COVOX_TEST
 if(offline&&(pio||pio_trace)){say("ATA options require live playback.\n");sys(6,in,0,0);return 2;}
 if(offline&&!wav){say("Decode-only requires WAV.\n");return 2;}
 if(!offline){
#endif
 fd=sys(5,(long)"/dev/covox",1,0);if(fd<0){say("Cannot open /dev/covox (root and node required)\n");return 2;}
#ifdef COVOX_TEST
 if(sys(5,(long)"/dev/covox",1,0)!=-16||io(COVOX_RATE,12345)!=-22||io(COVOX_START,0)!=-22){say("FAIL: exclusivity/rate/empty start\n");goto done;}
#endif
 if(io(COVOX_FAST,fast)||(trace && io(COVOX_TRACE,1))||(pit && io(COVOX_CLOCK,1))||(pio && io(COVOX_PIO_WINDOW,pio))||(pio_trace && io(COVOX_PIO_TRACE,1))||io(COVOX_RATE,rate)!=(int)rate)goto done;
 if(pit&&(divisor=io(COVOX_DIVISOR,0))<=0)goto done;
 say("Covox PCM at ");number(rate);say(" Hz; C7K ");say(pit?"experimental fast IRQ0\n":fast?"fast IRQ8\n":"generic IRQ8\n");if(pit){say("PIT divisor: ");number(divisor);say("; actual integer rate: ");number(1193182U/divisor);say(" Hz\n");}if(trace)say("PIT phase trace enabled (adds per-sample I/O)\n");if(pio>=2)say("Expanded ATA select/read polling windows enabled\n");if(pio==COVOX_PIO_COMPACT)say("Compact ATA read setup enabled\n");if(pio_trace)say("ATA PIC pending trace enabled\n");if(pio)say(pit?"Experimental PIT-only ATA read windows enabled\n":"Experimental RTC-only ATA read windows enabled\n");
#ifndef COVOX_TEST
 }else say("Decode only: no DAC or audio clock opened.\n");
#endif
#ifdef COVOX_TEST
 /* Two 1-second triangle tones at 440/660 Hz, no FPU. */
 {unsigned int phase=0,j,k;for(j=0;j<2;j++){unsigned int step=(j?660U:440U)*65536U/rate;for(k=0;k<rate*tone_seconds;k+=sizeof(buffer)){unsigned int len=rate*tone_seconds-k;if(len>sizeof(buffer))len=sizeof(buffer);for(i=0;i<(int)len;i++){unsigned int x=(phase>>8)&255;buffer[i]=64+((x<128?x:255-x));phase=(phase+step)&65535;}if(feed(buffer,len))goto done;}}}
#else
 if(wav){
  say("WAV input rate: ");number(wi.rate);say(" Hz; channels: ");number(wi.channels);say("; bits: ");number(wi.bits);say("; output rate: ");number(rate);say(" Hz\n");
  if(read_ahead)say("WAV read-ahead enabled: 16384-byte input batches\n");
  if(play_wav(in,&wi,&rs,read_ahead?sizeof(buffer):COVOX_CHUNK,&frames))goto done;
  say("WAV frames read: ");number(frames);say("; output frames: ");number(total);say("\n");
  if(!total){say("No complete output frames.\n");goto done;}
 }
 else{while((n=sys(3,in,(long)buffer,COVOX_CHUNK))>0)if(feed(buffer,n))goto done;if(n<0)goto done;}
#endif
#ifndef COVOX_TEST
 if(offline){say("Decoded checksum (sum of bytes): ");number(checksum);say("\n");rc=0;goto done;}
#endif
 if(drain())goto done;
 played=io(COVOX_PLAYED,0);under=io(COVOX_UNDERRUN,0);ticks=io(COVOX_ELAPSED,0);irqs=io(COVOX_IRQS,0);
 if(played<0||under<0||ticks<0||irqs<0)goto done;
 if(io(COVOX_STOP,0)||io(COVOX_RUNNING,0)||io(COVOX_QUEUED,0))goto done;
 say("Bytes submitted: ");number(total);say("\nSamples played: ");number(played);say("; underrun samples: ");number(under);say(pit?"\nAudio IRQ0 count: ":"\nIRQ8 count: ");number(irqs);say("; elapsed PIT ticks (100 Hz): ");number(ticks);say("\nExpected PCM duration seconds (rounded down): ");number(total/rate);say("\nWrite calls: ");number(writes);say("; wait calls: ");number(waits);say("; short writes: ");number(short_writes);say("; EAGAIN retries: ");number(retry_writes);say("\n");
 if(pio){int windows=io(COVOX_PIO_WINDOWS,0),nested=io(COVOX_PIO_IRQS,0);if(windows<0||nested<0)goto done;say("ATA read windows: ");number(windows);say(pit?"; PIT IRQs serviced inside windows: ":"; RTC IRQs serviced inside windows: ");number(nested);say("\n");if(pio>=2){int ew=io(COVOX_PIO_EXT_WINDOWS,0),ei=io(COVOX_PIO_EXT_IRQS,0);if(ew<0||ei<0)goto done;say("Expanded ATA windows: ");number(ew);say("; IRQs serviced: ");number(ei);say("\n");}if(pit){int deferred=io(COVOX_PIT_DEFERRED,0);if(deferred<0)goto done;say("PIT deferred tick-due IRQ entries: ");number(deferred);say("\n");}}
 if(trace){int gaps=io(COVOX_GAPS,0),min=io(COVOX_MIN_GAP,0),max=io(COVOX_MAX_GAP,0),late=io(COVOX_LATE_GAPS,0),shortgap=io(COVOX_SHORT_GAPS,0);
  if(gaps<0||min<0||max<0||late<0||shortgap<0)goto done;
  say("PIT phase gaps: ");number(gaps);say("; min/max PIT clocks: ");number(min);say("/");number(max);say("; nominal: ");number(1193182U/rate);say("\nGaps >150% nominal: ");number(late);say("; gaps <50% nominal: ");number(shortgap);say("\n");
 }
 rc=0;
 done:if(fd>=0){if(rc){int fault=io(COVOX_FAULT,0);say("Driver watchdog fault: ");if(fault>=0)number(fault);else say("unavailable");say("\n");io(COVOX_STOP,0);}sys(6,fd,0,0);}if(in>=0)sys(6,in,0,0);
#ifdef COVOX_TEST
 if(!rc){
  /* Let the PIT tail finish at the next logical tick, then test close
   * during actual playback on the selected clock, not just an armed stream. */
  int delay[2]={0,20000000};
  if(pit&&sys(162,(long)delay,0,0))return 3;
  fd=sys(5,(long)"/dev/covox",1,0);if(fd<0)return 3;
  if(io(COVOX_PLAYED,0)||(pit&&(io(COVOX_CLOCK,1)||io(COVOX_RATE,rate)!=(int)rate))||sys(4,fd,(long)buffer,sizeof(buffer))!=(int)sizeof(buffer)||io(COVOX_START,0)){
   sys(6,fd,0,0);return 3;
  }
  if(pit&&(sys(162,(long)delay,0,0)||io(COVOX_PLAYED,0)<=0)){sys(6,fd,0,0);return 3;}
  sys(6,fd,0,0);
  if(pit&&sys(162,(long)delay,0,0))return 3;
  fd=sys(5,(long)"/dev/covox",1,0);if(fd<0)return 3;sys(6,fd,0,0);
  say("PASS: sample count, exclusivity, stop and active close/reopen; verify audible tones.\n");
 }
#endif
 if(rc){say("FAIL: stream did not progress or ioctl/write failed; bytes submitted: ");number(total);say("\n");}return rc;}

#ifndef COVOX_HOST_TEST
void entry(unsigned int *sp){sys(1,run(sp[0],(char **)(sp+1)),0,0);for(;;){}}

#endif
