/* Fiwix/Linux i386 raw syscall benchmark; no libc, no FPU. */
#define N 4096
static unsigned char buf[N], rd[N];
static int descriptors[256];
static int sys(int n,int a,int b,int c){int r;__asm__ volatile("int $0x80":"=a"(r):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");return r;}
static int eq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void say(const char*s){int n=0;while(s[n])n++;sys(4,1,(int)s,n);}
static int openf(const char*p,int flags){return sys(5,(int)p,flags,0600);}
static int closef(int fd){return sys(6,fd,0,0);}
static int main(int argc,char**argv){int i,j,fd,pid,status,r,n;const char *mode,*path;
 if(argc<2)return 2;mode=argv[1];path=argc>=3?argv[2]:"/dev/null";
 if(eq(mode,"syscall")){for(i=0;i<30000;i++)if(sys(20,0,0,0)<0)return 3;return 0;}
 if(eq(mode,"fork")){for(i=0;i<20;i++){pid=sys(2,0,0,0);if(pid==0)sys(1,0,0,0);if(pid<0)return 4;status=-1;if(sys(7,pid,(int)&status,0)!=pid||status!=0)return 5;}return 0;}
 if(eq(mode,"fd")){
    int expected=256, high;
    for(i=0;i<256;i++)if(sys(55,i,1,0)>=0)expected--;
    n=0;while(n<256&&(fd=openf("/dev/null",0))>=0)descriptors[n++]=fd;
    if(n!=expected||n<1){say("FAIL: could not reach original 256-descriptor capacity\n");return 7;}
    high=descriptors[n-1];if(sys(55,high,2,1)<0||sys(55,high,1,0)!=1)return 16;
    pid=sys(2,0,0,0);if(pid==0){int ok=sys(55,high,1,0)==1&&sys(55,high,2,0)==0&&closef(high)==0;sys(1,ok?0:1,0,0);}
    if(pid<0)return 17;status=-1;if(sys(7,pid,(int)&status,0)!=pid||status!=0)return 18;
    if(sys(55,high,1,0)!=1)return 19;
    for(i=0;i<n;i++)if(closef(descriptors[i])<0)return 6;
    say("PASS: full 256-descriptor capacity and fork/close/flag isolation\n");return 0;
 }
 if(eq(mode,"open")){for(i=0;i<1000;i++){fd=openf("/dev/null",0);if(fd<0||closef(fd)<0)return 8;}return 0;}
 if(eq(mode,"io")){for(i=0;i<N;i++)buf[i]=(unsigned char)(i*13+7);fd=openf(path,0102|01000);if(fd<0)return 9;for(i=0;i<64;i++)if(sys(4,fd,(int)buf,N)!=N)return 10;if(sys(19,fd,0,0)!=0)return 11;for(j=0;j<4;j++){if(sys(19,fd,0,0)!=0)return 12;for(i=0;i<64;i++){r=sys(3,fd,(int)rd,N);if(r!=N)return 13;for(n=0;n<N;n++)if(rd[n]!=buf[n])return 14;}}if(closef(fd)<0)return 15;return 0;}
 return 2;
}
void entry(unsigned int*stack){int r=main(stack[0],(char**)(stack+1));sys(1,r,0,0);for(;;){}}
