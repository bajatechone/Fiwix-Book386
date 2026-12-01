/* Actual guest test. Port 0x80 reads only, never writes to a device. */
static int sys(int n,int a,int b,int c){int r;__asm__ volatile("int $0x80":"=a"(r):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");return r;}
static void say(const char*s){int n=0;while(s[n])n++;sys(4,1,(int)s,n);}
static void hex(unsigned int n){char s[11];int i;s[0]='0';s[1]='x';for(i=0;i<8;i++)s[i+2]="0123456789abcdef"[(n>>(28-4*i))&15];s[10]=0;say(s);}
static void show(const char *label,int value){say(label);hex((unsigned int)value);say("\n");}
static void quit(int status){sys(1,status,0,0);for(;;){}}
static void readport(void){unsigned char x;__asm__ volatile("inb $0x80,%0":"=a"(x));}
static unsigned int flags(void){unsigned int x;__asm__ volatile("pushfl; popl %0":"=r"(x));return x;}
static int perm(unsigned int from,unsigned int num,int grant){int r=sys(101,from,num,grant);if(r){show("ioperm returned ",r);show("port ",from);show("count ",num);}return r;}
static int probe(int grant,int revoke,int verbose){int pid,st=-1,r;int deny=!grant||revoke;
 pid=sys(2,0,0,0);if(!pid){if(verbose)show("child EFLAGS=",flags());if(flags()&0x3000)quit(13);if(grant&&perm(0x80,1,1))quit(10);if(revoke&&perm(0x80,1,0))quit(11);readport();if(deny)say("ERROR: denied port read returned normally\n");quit(0);}
 if(pid<0){show("fork error=",pid);return 0;}
 do{r=sys(7,pid,(int)&st,0);}while(r==-4);
 if(verbose||r!=pid||(deny?((st&127)!=11):st!=0)){show("child pid=",pid);show("wait returned=",r);show("raw wait status=",st);}
 return r==pid&&(deny?((st&127)==11):st==0);
}
static int main(void){int i;if(sys(49,0,0,0)!=0){say("Run as root to test ioperm.\n");return 2;}
 show("parent initial EFLAGS=",flags());if(flags()&0x3000){say("Unexpected IOPL; test cannot validate denial\n");return 14;}
 say("Probe unprivileged child before any grant\n");if(!probe(0,0,1))return 15;
 say("Grant parent port 0x80\n");if(perm(0x80,1,1))return 3;readport();
 say("Probe child non-inheritance\n");if(!probe(0,0,1))return 4;readport();
 say("Probe explicit child grant\n");if(!probe(1,0,1))return 5;readport();
 say("Probe child grant then revoke\n");if(!probe(1,1,1))return 6;readport();
 if(perm(65535,1,1)||perm(65535,1,0))return 7;
 if(perm(32767,2,1)||perm(32767,2,0))return 8;
 if(sys(101,-1,1,1)!=-22||sys(101,65535,2,1)!=-22)return 9;
 if(perm(0x80,1,0))return 10;
 say("Probe denial after parent revoke\n");if(!probe(0,0,1))return 16;
 for(i=0;i<16;i++)if(!probe(1,0,0))return 12;
 say("PASS: I/O permission isolation, switching, revoke, full port range and repeated allocation\n");return 0;}
void entry(unsigned int *sp){(void)sp;quit(main());}
