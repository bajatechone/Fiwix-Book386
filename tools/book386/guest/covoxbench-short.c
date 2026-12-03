/* Fixed integer workload, i386 compatible; no FPU or libc. MIT. */
static int syscall3(int n,int a,int b,int c){int r;__asm__ volatile("int $0x80":"=a"(r):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");return r;}
static void print(const char *s){unsigned n=0;while(s[n])++n;syscall3(4,1,(int)s,n);}
static unsigned work(void){unsigned x=0x12345678U,i;for(i=0;i<2000000U;i++){x^=x<<13;x^=x>>17;x^=x<<5;}return x;}
void entry(unsigned *sp){unsigned x=work();char s[12]="0x00000000\n";unsigned i;static const char hex[]="0123456789abcdef";(void)sp;for(i=0;i<8;i++)s[9-i]=hex[(x>>(4*i))&15];print("Integer iterations: 2000000; checksum: ");print(s);syscall3(1,x==EXPECTED?0:1,0,0);for(;;){}}
