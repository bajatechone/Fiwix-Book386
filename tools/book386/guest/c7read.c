/* C7D: bounded sequential read + independent standard CRC32. No audio, no FPU. */
static int sys(int n,long a,long b,long c){int r;__asm__ volatile("int $0x80":"=a"(r):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");return r;}
static void say(const char*s){int n=0;while(s[n])n++;sys(4,1,(long)s,n);}
static void num(unsigned n){char b[11];int i=11;do{b[--i]='0'+n%10;n/=10;}while(n);sys(4,1,(long)(b+i),11-i);}
static unsigned tab[256];static unsigned char buf[4096];
static unsigned crc_update(unsigned crc,const unsigned char *p,unsigned n){while(n--)crc=tab[(crc^*p++)&255]^(crc>>8);return crc;}
static void init(void){unsigned i,j,x;for(i=0;i<256;i++){x=i;for(j=0;j<8;j++)x=(x>>1)^((x&1)?0xedb88320U:0);tab[i]=x;}}
static void report(const char *s,unsigned n){say(s);num(n);say("\n");}
static int run(unsigned argc,char **argv){int f,n;unsigned total=0,crc=~0U,next=1048576U; if(argc!=2){say("Usage: c7read FILE\n");return 2;}init();f=sys(5,(long)argv[1],0,0);if(f<0){say("Open failed\n");return 1;}report("READ begin offset=",0);for(;;){n=sys(3,f,(long)buf,sizeof(buf));if(n<0){report("READ failed offset=",total);sys(6,f,0,0);return 1;}if(!n)break;crc=crc_update(crc,buf,(unsigned)n);if(total>0x7fffffffU-(unsigned)n){sys(6,f,0,0);return 1;}total+=n;if(total>=next){report("READ completed bytes=",total);next+=1048576U;}}sys(6,f,0,0);report("READ total=",total);report("CRC32 decimal=",~crc);return 0;}
void entry(unsigned *sp){sys(1,run(sp[0],(char **)(sp+1)),0,0);for(;;){}}
