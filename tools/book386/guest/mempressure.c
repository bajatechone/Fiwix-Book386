/* Fiwix/Linux i386 test: demand-touch and verify anonymous pages. No libc. */
#define PAGE 4096U
#define MIB 1048576U
static volatile unsigned char arena[12U*MIB] __attribute__((aligned(4096)));
static int sys(int n,int a,int b,int c){int r;__asm__ volatile("int $0x80":"=a"(r):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");return r;}
static void say(const char*s){int n=0;while(s[n])n++;sys(4,1,(int)s,n);}
static unsigned int num(const char*s){unsigned int n=0;if(!*s)return 0;while(*s){if(*s<'0'||*s>'9'||n>12)return 0;n=n*10+*s++-'0';}return n;}
static unsigned int pattern(unsigned int page,unsigned int off){return ((page*29U)^(page>>8)^(off*13U)^0x5aU)&255U;}
static int test(int argc,char **argv){unsigned int mb,i,j,bytes; if(argc!=2 || !(mb=num(argv[1])) || mb>12){say("Usage: mempressure 1..12 (MiB)\n");return 2;}
 bytes=mb*MIB;say("Touching each page; no disk writes by test.\n");
 for(i=0;i<bytes;i+=PAGE){for(j=0;j<PAGE;j+=257U)arena[i+j]=(unsigned char)pattern(i/PAGE,j);arena[i+PAGE-1]=(unsigned char)pattern(i/PAGE,PAGE-1);}
 say("All requested pages touched. Verifying in reverse order.\n");
 for(i=bytes;i;){i-=PAGE;for(j=0;j<PAGE;j+=257U)if(arena[i+j]!=pattern(i/PAGE,j)){say("FAIL: page content mismatch\n");return 3;}if(arena[i+PAGE-1]!=pattern(i/PAGE,PAGE-1))return 4;}
 say("PASS: every requested anonymous page touched and verified\n");return 0;}
void entry(unsigned int *stack){sys(1,test(stack[0],(char**)(stack+1)),0,0);for(;;){}}
