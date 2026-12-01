/* Real user-mode fault, disk page-out/in, fork, COW and unmap/exit checks. */
#define PAGE 4096U
#define MIB 1048576U
#define WORDS 1024U
static volatile unsigned int arena[64U*MIB/4] __attribute__((aligned(4096)));
static int sys(int n,int a,int b,int c){int r;__asm__ volatile("int $0x80":"=a"(r):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");return r;}
static void say(const char*s){int n=0;while(s[n])n++;sys(4,1,(int)s,n);}
static void say_number(unsigned int value)
{
 char digits[11], *out=digits+sizeof(digits)-1;
 *out=0;
 do { *--out='0'+value%10; value/=10; } while(value);
 say(out);
}
static unsigned int num(const char*s){unsigned int n=0;if(!*s)return 0;while(*s){if(*s<'0'||*s>'9'||n>64)return 0;n=n*10+*s++-'0';}return n;}
static int same(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void progress(const char *stage,unsigned int mb){char digits[4];unsigned int n=0; say(stage);if(mb>=10)digits[n++]='0'+mb/10;digits[n++]='0'+mb%10;digits[n]=0;say(digits);say(" MiB\n");}
static unsigned int seed(unsigned int p){return 0x3865a123U^(p*0x9e3779b9U);}
static unsigned int next(unsigned int v){return v+0x01010101U;}
static int verify(unsigned int p,unsigned int mask){unsigned int j,v=seed(p);for(j=0;j<WORDS;j++,v=next(v))if(arena[p*WORDS+j]!=(v^mask))return 1;return 0;}
static void fill(unsigned int p,unsigned int mask){unsigned int j,v=seed(p);for(j=0;j<WORDS;j++,v=next(v))arena[p*WORDS+j]=v^mask;}
static int test(int argc,char **argv){unsigned int mb,p,np;int pid,status=0,r,fd[2],basic;unsigned int pipebuf[16],j,v;
 if((argc!=2&&argc!=3)||!(mb=num(argv[1]))||mb>64||(argc==3&&!same(argv[2],"basic")&&!same(argv[2],"global")&&!same(argv[2],"drain"))){say("Usage: swappressure 1..64 [basic|global|drain]\n");return 2;}
 basic=argc==3 && same(argv[2],"basic");
 if(argc==3 && same(argv[2],"global") && mb>16){say("Global test uses two independent allocations of up to 16 MiB each.\n");return 2;}
 np=mb*256U;say("Writing EVERY word of every requested page.\n");
 for(p=0;p<np;p++){fill(p,0);if((p&255U)==255U)progress("Written: ",(p+1)/256U);}
 if(argc==3 && same(argv[2],"drain")) {
  /* Retain lower half (likely swapped), release upper resident half.
   * Drain the live remaining mapping and verify it with swap disabled. */
  say("Drain test: unmapping upper half.\n");
  if(sys(91,(int)&arena[(np/2)*WORDS],(np/2)*PAGE,0)<0)return 11;
  say("Drain test: requesting swapoff with live swapped pages.\n");
  r=sys(115,(int)"/dev/hdb1",0,0);
  if(r<0) {
   say("FAIL: live swapoff refused with errno ");say_number(-r);say("\n");
  } else {
   say("Swap disabled; verifying remaining data.\n");
  }
  for(p=0;p<np/2;p++)if(verify(p,0)){
   say("FAIL: drain data mismatch\n");
   if(!r)sys(87,(int)"/dev/hdb1",0,0);
   return 17;
  }
  if(r<0) {
   say("PASS: retained data verified after refused swapoff.\n");
   return 16;
  }
  if(sys(87,(int)"/dev/hdb1",0,0)<0){say("FAIL: reenable after drain\n");return 18;}
  say("PASS: live swapoff drain, retained bytes verified, reenabled.\n");return 0;
 }
 if(argc==3 && same(argv[2],"global")) {
  /* exec creates independent anonymous pages; parent sleeps in wait4. */
  char *childargv[]={"/bin/swappressure",argv[1],"basic",0}; char *env[]={0};
  say("Global test: parent filled; starting independent child.\n");
  pid=sys(2,0,0,0); if(pid<0)return 3;
  if(!pid){sys(11,(int)childargv[0],(int)childargv,(int)env);sys(1,13,0,0);for(;;){}}
  r=sys(7,pid,(int)&status,0); if(r!=pid||status){say("FAIL: global child\n");return 14;}
  say("Global test: child passed; verifying all parent pages.\n");
  for(p=np;p;){if(verify(--p,0)){say("FAIL: global parent mismatch\n");return 15;}if(!(p&255U))progress("Verified: ",(np-p)/256U);}
  say("PASS: independent concurrent address spaces, every byte verified.\n");return 0;
 }
 if(basic){say("Verifying in reverse order (all bytes, no fork).\n");for(p=np;p;){if(verify(--p,0)){say("FAIL: basic data mismatch\n");return 12;}if(!(p&255U))progress("Verified: ",(np-p)/256U);}say("PASS: basic paging, every byte verified.\n");return 0;}
 say("All pages written; testing kernel read of first anonymous page through pipe.\n");
 if(sys(42,(int)fd,0,0)<0){say("FAIL: pipe creation\n");return 8;}
 r=sys(4,fd[1],(int)arena,sizeof(pipebuf));
 if(r!=sizeof(pipebuf)||sys(3,fd[0],(int)pipebuf,sizeof(pipebuf))!=sizeof(pipebuf)){say("FAIL: kernel pipe copy\n");return 9;}
 sys(6,fd[0],0,0);sys(6,fd[1],0,0);
 for(j=0,v=seed(0);j<16;j++,v=next(v))if(pipebuf[j]!=v){say("FAIL: kernel copy data mismatch\n");return 10;}
 say("Kernel copy passed; verifying fork snapshot and private writes.\n");
 pid=sys(2,0,0,0);if(pid<0){say("FAIL: fork\n");return 3;}
 if(!pid){for(p=0;p<np;p+=257U){if(verify(p,0))sys(1,4,0,0);fill(p,0xa5a5a5a5U);if(verify(p,0xa5a5a5a5U))sys(1,5,0,0);}sys(1,0,0,0);for(;;){}}
 r=sys(7,pid,(int)&status,0);if(r!=pid||status){say("FAIL: child status or data\n");return 6;}
 say("Child passed. Verifying parent in reverse order (all bytes).\n");
 for(p=np;p;){if(verify(--p,0)){say("FAIL: parent data mismatch\n");return 7;}if(!(p&255U))progress("Verified: ",(np-p)/256U);}
 say("Unmapping first half; verifying remaining mapping.\n");
 if(sys(91,(int)arena,(np/2)*PAGE,0)<0||verify(np/2,0)||verify(np-1,0)){say("FAIL: partial munmap or remaining data\n");return 11;}
 say("PASS: all bytes verified; fork snapshot, kernel copy, and partial unmap.\n");return 0;}
void entry(unsigned int *stack){sys(1,test(stack[0],(char**)(stack+1)),0,0);for(;;){}}
