/* Static Linux i386 ABI test, no libc; run on Fiwix, not the host. */
static int sys(int n,int a,int b,int c){int r;__asm__ volatile("int $0x80":"=a"(r):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");return r;}
static void say(const char*s){int n=0;while(s[n])n++;sys(4,1,(int)s,n);}
static int openopl(void){return sys(5,(int)"/dev/opl3",1,0);}
static int pausems(int ms){int t[2]={0,20000000};while(ms>0){if(sys(162,(int)t,0,0))return -1;ms-=20;}return 0;}
static int fd;
static unsigned char cmds[192];static int n;
static void reg(int r,int v){cmds[n++]=r;cmds[n++]=r>>8;cmds[n++]=v;}
static int flush(void){int rc=sys(4,fd,(int)cmds,n);int ok=rc==n;n=0;return ok;}
static int tone(int ch,int pan,int key){static const unsigned char slots[]={0,1,2,8,9,10,16,17,18};int b=(ch/9)*256,c=ch%9,m=slots[c],s=m+3;
 if(!key){reg(b+0xb0+c,0);return flush();}
 reg(b+0xb0+c,0);reg(b+0x20+m,1);reg(b+0x20+s,1);reg(b+0x40+m,0x3f);reg(b+0x40+s,0x16);
 reg(b+0x60+m,0xf2);reg(b+0x60+s,0xf2);reg(b+0x80+m,0x4f);reg(b+0x80+s,0x4f);reg(b+0xe0+m,0);reg(b+0xe0+s,0);
 reg(b+0xc0+c,pan|1);reg(b+0xa0+c,0x44);reg(b+0xb0+c,0x32);return flush();}
static int main(void){int i,p,st=-1;unsigned char bad[]={0x20,0,1,4,0,0x21};
 fd=openopl();if(fd<0){say("FAIL: cannot open /dev/opl3 (root, node and OPL3 required)\n");return 1;}
 if(openopl()!=-16){say("FAIL: exclusive open\n");return 2;}
 if(sys(4,fd,(int)bad,1)!=-22||sys(4,fd,(int)bad,6)!=-22){say("FAIL: malformed/forbidden register batch\n");return 3;}
 say("Listen: nine left tones, then nine right tones.\n");
 for(i=0;i<18;i++){if(!tone(i,i<9?0x10:0x20,1)||pausems(120)||!tone(i,0,0)||pausems(60))return 4;}
 if(sys(54,fd,0x4f01,0))return 5;
 if(sys(6,fd,0,0))return 6;
 p=sys(2,0,0,0);if(p==0){fd=openopl();if(fd<0||!tone(9,0x30,1))return 7;return 0;}
 if(p<0)return 8;do{i=sys(7,p,(int)&st,0);}while(i==-4);if(i!=p||st)return 9;
 fd=openopl();if(fd<0)return 10;sys(6,fd,0,0);
 say("PASS: both banks, 18 channels, write validation, exclusivity, reset, exit/reopen. Verify audible tones and silence manually.\n");return 0;}
void entry(unsigned int *sp){(void)sp;sys(1,main(),0,0);for(;;){}}
