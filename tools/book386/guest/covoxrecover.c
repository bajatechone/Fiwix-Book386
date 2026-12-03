/* C7B guest: force producer starvation without waiting in an audio ioctl. MIT */
#include "../../../include/fiwix/covox.h"
static int sys(int n,long a,long b,long c){int r;__asm__ volatile("int $0x80":"=a"(r):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");return r;}
static void say(const char *p){unsigned n=0;while(p[n])n++;sys(4,1,(long)p,n);}
static unsigned char data[256];
static int fd;
static int io(int op,int arg){return sys(54,fd,op,arg);}
static int open_dac(int pit){fd=sys(5,(long)"/dev/covox",1,0);if(fd<0)return -1;if(pit&&io(COVOX_CLOCK,1))return -1;return io(COVOX_RATE,8192)==8192?0:-1;}
static int run(int pit){int delay[2]={3,0},rc=1,i;
 for(i=0;i<256;i++)data[i]=128;
 if(open_dac(pit))goto done;
 if(sys(4,fd,(long)data,sizeof(data))!=sizeof(data)||io(COVOX_START,0))goto done;
 say("Starving producer deliberately for 3 guest seconds; no audio ioctl wait.\n");
 if(sys(162,(long)delay,0,0)||io(COVOX_FAULT,0)!=COVOX_FAULT_STARVED||io(COVOX_RUNNING,0)||io(COVOX_QUEUED,0)||io(COVOX_PLAYED,0)!=sizeof(data)||sys(4,fd,(long)data,sizeof(data))!=-5)goto done;
 sys(6,fd,0,0);fd=-1;delay[0]=0;delay[1]=100000000;
 if(sys(162,(long)delay,0,0)||open_dac(pit)||io(COVOX_FAULT,0))goto done;
 if(sys(4,fd,(long)data,sizeof(data))!=sizeof(data)||io(COVOX_START,0)||io(COVOX_END,0)||io(COVOX_DRAIN,0)||io(COVOX_PLAYED,0)!=sizeof(data)||io(COVOX_STOP,0))goto done;
 rc=0;say("PASS: watchdog stopped starved stream, sticky EIO, reopen/drain\n");
 done:if(fd>=0){io(COVOX_STOP,0);sys(6,fd,0,0);}if(rc)say("FAIL: watchdog/reopen\n");return rc;}
void entry(unsigned *sp){char **v=(char **)(sp+1);int pit=sp[0]==2&&v[1][0]=='-'&&v[1][1]=='p'&&!v[1][2];sys(1,run(pit),0,0);for(;;){}}
