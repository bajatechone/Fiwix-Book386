/* Book386 A4 MIDI player. Original implementation; Fiwix license.
 * SMF 0/1, PPQN, fixed-point OPL3 synthesis; no libc in guest. */
#ifdef HOST
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <stdlib.h>
#else
static int sys(int n,int a,int b,int c){int r;__asm__ volatile("int $0x80":"=a"(r):"0"(n),"b"(a),"c"(b),"d"(c):"memory","cc");return r;}
#endif
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;
#define MAXFILE (512*1024)
#define MAXTRACK 128
#define VOICES 18
#define MAXUS 3600000000U
#ifndef BOOK386_LIVE_MIDI
static u8 data[MAXFILE+1];
static unsigned length;
#endif
#ifndef HOST
static int fd=-1;
#endif
static int check,failed;
static u32 writes,notes,steals,peak;
#ifndef BOOK386_LIVE_MIDI
static u32 events,late,maxlate,duration;
#endif
static unsigned char cmds[192];static unsigned nc;
#ifndef BOOK386_LIVE_MIDI
#ifndef HOST
static int slen(const char*s){int n=0;while(s[n])n++;return n;}
#endif
static int eq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void say(const char*s){
#ifdef HOST
 fputs(s,stdout);
#else
 sys(4,1,(int)s,slen(s));
#endif
}
static void num(u32 n){char b[12];int i=11;b[i]=0;do{b[--i]='0'+n%10;n/=10;}while(n);say(b+i);}
static void stat(const char*s,u32 n){say(s);num(n);say("\n");}
static int err(const char*s){say("FAIL: ");say(s);say("\n");return 1;}
static int load(const char*path){int f,r;length=0;
#ifdef HOST
 f=open(path,O_RDONLY);
#else
 f=sys(5,(int)path,0,0);
#endif
 if(f<0)return 0;
 while(length<sizeof(data)){
#ifdef HOST
 r=read(f,data+length,sizeof(data)-length);
#else
 r=sys(3,f,(int)(data+length),sizeof(data)-length);
#endif
 if(r<0){length=0;break;}if(!r)break;length+=r;}
#ifdef HOST
 close(f);
#else
 sys(6,f,0,0);
#endif
 return length>0&&length<=MAXFILE;
}
static u32 be16(const u8*p){return ((u32)p[0]<<8)|p[1];}
static u32 be32(const u8*p){return (be16(p)<<16)|be16(p+2);}
static int tag(const u8*p,const char*s){return p[0]==s[0]&&p[1]==s[1]&&p[2]==s[2]&&p[3]==s[3];}
typedef struct{const u8*p,*end;u32 tick,tempo;u8 run,status,a,b,kind,done;} Track;
static Track tr[MAXTRACK];static unsigned nt,ppqn,format;
static int vlq(Track*t,u32*v){unsigned i;u32 n=0;for(i=0;i<4;i++){u8 x;if(t->p==t->end)return 0;x=*t->p++;n=(n<<7)|(x&127);if(!(x&128)){*v=n;return 1;}}return 0;}
/* Parse exactly one event and retain its absolute tick for a k-way merge. */
static int next(Track*t){u32 d,n;u8 s,m;const u8*p;
 if(t->done)return 1;
 if(!vlq(t,&d)||d>0xffffffffU-t->tick||t->p==t->end)return 0;
 t->tick+=d;s=*t->p++;t->kind=0;t->a=t->b=0;
 if(s<128){if(t->run<0x80||t->run>=0xf0)return 0;t->p--;s=t->run;}
 if(s<0xf0){t->run=s;t->status=s;m=s&0xf0;n=(m==0xc0||m==0xd0)?1:2;
  if((u32)(t->end-t->p)<n||t->p[0]>=128||(n==2&&t->p[1]>=128))return 0;
  t->a=*t->p++;if(n==2)t->b=*t->p++;t->kind=1;return 1;}
 t->run=0;
 if(s==0xff){if(t->p==t->end)return 0;m=*t->p++;if(!vlq(t,&n)||(u32)(t->end-t->p)<n)return 0;p=t->p;t->p+=n;
  if(m==0x2f){if(n||t->p!=t->end)return 0;t->kind=3;}
  else if(m==0x51){if(n!=3)return 0;t->tempo=((u32)p[0]<<16)|((u32)p[1]<<8)|p[2];if(!t->tempo)return 0;t->kind=2;}
  return 1;}
 if(s==0xf0||s==0xf7){if(!vlq(t,&n)||(u32)(t->end-t->p)<n)return 0;t->p+=n;return 1;}
 return 0;
}
static int header(void){const u8*p=data,*end=data+length;u32 n;unsigned i;
 if(length<14||!tag(p,"MThd"))return 0;
 n=be32(p+4);if(n<6||n>length-8)return 0;
 format=be16(p+8);nt=be16(p+10);ppqn=be16(p+12);
 if(format>1||!nt||nt>MAXTRACK||(format==0&&nt!=1)||!ppqn||(ppqn&0x8000))return 0;
 p+=8+n;for(i=0;i<nt;){if(end-p<8)return 0;
 n=be32(p+4);if(n>(u32)(end-p-8))return 0;
  if(tag(p,"MTrk")){Track*t=&tr[i++];t->p=p+8;t->end=t->p+n;t->tick=0;t->run=0;t->done=0;if(!next(t))return 0;}p+=8+n;}
 return p==end;
}
#endif
static int validreg(unsigned r,unsigned v){unsigned l=r&255;
 if(r>511||v>255)return 0;
 if(r==0x104)return v<=63;
 if(r==0xbd)return 1;
 if((l>=0x20&&l<=0x35)||(l>=0x40&&l<=0x55)||(l>=0x60&&l<=0x75)||(l>=0x80&&l<=0x95)||(l>=0xe0&&l<=0xf5))return (l&31)<22&&(l&7)<6;
 return (l>=0xa0&&l<=0xa8)||(l>=0xb0&&l<=0xb8)||(l>=0xc0&&l<=0xc8);
}
#ifdef HOST
static u8 regs[512];static unsigned keys,bank1keys;
#endif
static void flush(void){int r;if(!nc||failed)return;
 if(!check){
#ifdef HOST
  r=-1;
#else
  r=sys(4,fd,(int)cmds,nc);
#endif
  if(r!=(int)nc){failed=1;return;}}
#ifdef HOST
 for(unsigned i=0;i<nc;i+=3){unsigned reg=cmds[i]+256*cmds[i+1];u8 val=cmds[i+2];if((reg&255)>=0xb0&&(reg&255)<=0xb8&&(val&32)&&!(regs[reg]&32)){keys++;if(reg>=256)bank1keys++;}regs[reg]=val;}
#endif
 writes+=nc/3;nc=0;
}
static void reg(unsigned r,unsigned v){if(failed)return;if(!validreg(r,v)){failed=1;return;}if(nc==sizeof(cmds))flush();if(failed)return;cmds[nc++]=r;cmds[nc++]=r>>8;cmds[nc++]=v;}
/* Native two-operator GM program and percussion patches. */
typedef struct{u8 m,c,ml,cl,ma,ca,ms,cs,mw,cw,fb;} Patch;
#include "gm_bank.h"
static u8 used_program[GM_PROGRAMS],used_drum[GM_DRUMS];
static unsigned programs_used,drums_used;
static unsigned four_limit, pairmask, four_notes, fallback, peak_four, peak_slots;
typedef struct{unsigned prog,vol,expr,pan,bend,sustain,rpnm,rpnl,range,cents;} Chan;
typedef struct{unsigned live,held,ch,note,vel,seq,patchid,pitch,four,tail;} Voice;
static Chan ch[16];static Voice voice[VOICES];static unsigned serial;
static const u8 slots[9]={0,1,2,8,9,10,16,17,18};
static unsigned base(unsigned i){return (i/9)*256;}
static unsigned creg(unsigned i,unsigned r){return base(i)+r+i%9;}
static unsigned oreg(unsigned i,unsigned r,unsigned carrier){return base(i)+r+slots[i%9]+3*carrier;}
#include "gm_four.h"
static const Patch*vp(Voice*v){return v->patchid<GM_PROGRAMS?&patch[v->patchid]:&drum[v->patchid-GM_PROGRAMS];}
/* Frequency in OPL block-zero F-number units, Q8. Generated offline. */
static const u32 fq[128]={
 44144U,46769U,49550U,52497U,55618U,58925U,62429U,66142U,
 70075U,74241U,78656U,83333U,88288U,93538U,99100U,104993U,
 111236U,117851U,124859U,132283U,140149U,148483U,157312U,166666U,
 176577U,187077U,198201U,209987U,222473U,235702U,249717U,264566U,
 280298U,296966U,314624U,333333U,353154U,374153U,396402U,419973U,
 444946U,471404U,499435U,529133U,560597U,593932U,629249U,666666U,
 706308U,748307U,792803U,839946U,889892U,942808U,998870U,1058266U,
 1121193U,1187863U,1258497U,1333331U,1412615U,1496614U,1585607U,1679892U,
 1779784U,1885615U,1997740U,2116531U,2242387U,2375726U,2516994U,2666662U,
 2825230U,2993227U,3171214U,3359784U,3559567U,3771230U,3995479U,4233063U,
 4484774U,4751452U,5033988U,5333325U,5650461U,5986455U,6342428U,6719568U,
 7119135U,7542460U,7990958U,8466125U,8969547U,9502905U,10067977U,10666650U,
 11300922U,11972909U,12684856U,13439136U,14238269U,15084921U,15981917U,16932251U,
 17939095U,19005809U,20135953U,21333299U,22601843U,23945819U,25369711U,26878273U,
 28476538U,30169841U,31963833U,33864502U,35878190U,38011618U,40271907U,42666599U,
 45203687U,47891638U,50739423U,53756546U,56953077U,60339683U,63927667U,67729004U,
};
static void frequency(unsigned i,int on){Voice*v=&voice[i];Chan*c=&ch[v->ch];int p=(int)v->pitch*256;unsigned k,frac,f,b=0;
 if(v->ch!=9)p+=((int)c->bend-8192)*(int)(c->range*256+c->cents*256/100)/8192;
 if(p<0)p=0;
 if(p>127*256)p=127*256;
 k=(unsigned)p>>8;frac=p&255;
 f=fq[k];if(k<127)f+=((fq[k+1]-f)*frac)>>8;f=(f+128)>>8;
 while(f>1023&&b<7){f=(f+1)>>1;b++;}if(f>1023)f=1023;
 reg(creg(i,0xa0),f&255);reg(creg(i,0xb0),(f>>8)|(b<<2)|(on?32:0));
}
/* Log-ish level curve approximates MIDI loudness with OPL attenuation. */
static unsigned attenuation(Voice*v){Chan*c=&ch[v->ch];unsigned a=(v->vel*c->vol*c->expr+8064)/16129,tl=0;
 if(!a)return 63;
 while(a<64){a*=2;tl+=8;}tl+=(127-a)*8/64;return tl>63?63:tl;}
static unsigned sat(unsigned a){return a>63?63:a;}
/* OPL3 register 104: six pairs (0+3,1+4,2+5,9+12,10+13,11+14).
 * Only primary slots own logical notes; a secondary is reserved while its
 * primary is live. Pair mode remains during release until a slot is reused. */
static const u8 pairs[6]={0,1,2,9,10,11};
static unsigned pairbit(unsigned i){unsigned n=i%9;return n<6?1U<<((i/9)*3+n%3):0;}
static unsigned primary(unsigned i){return i%9>=3&&i%9<6?i-3:i;}
static int busy(unsigned i){unsigned p=primary(i);return voice[i].live||(p!=i&&voice[p].live&&voice[p].four);}
static unsigned carriers(unsigned alg){static const u8 mask[4]={8,10,9,13};return mask[alg];}
static void mute(unsigned i){reg(oreg(i,0x40,0),63);reg(oreg(i,0x40,1),63);}
static void levelpair(unsigned i,const Patch*p,unsigned a,unsigned mask){
 reg(oreg(i,0x40,0),(p->ml&0xc0)|sat((p->ml&63)+((mask&1)?a:0)));
 reg(oreg(i,0x40,1),(p->cl&0xc0)|sat((p->cl&63)+((mask&2)?a:0)));}
static void level(unsigned i){Voice*v=&voice[i];const Patch*p=vp(v);unsigned a=attenuation(v);
 if(v->four){const FourPatch*f=&fourbank[v->patchid];unsigned m=carriers(f->alg);
  levelpair(i,&f->a,a,m);levelpair(i+3,&f->b,a,m>>2);
 }else levelpair(i,p,a,(p->fb&1)?3:2);}
static void pan(unsigned i){Voice*v=&voice[i];const Patch*p=vp(v);unsigned a=ch[v->ch].pan,st=a<40?0x10:a>87?0x20:0x30;
 if(v->four){const FourPatch*f=&fourbank[v->patchid];reg(creg(i,0xc0),(f->a.fb&14)|(f->alg>>1)|st);reg(creg(i+3,0xc0),(f->b.fb&14)|(f->alg&1)|st);}
 else reg(creg(i,0xc0),p->fb|st);}
static void off(unsigned i,int hard){Voice*v=&voice[i];if(!v->live&&!v->tail)return;
 if(v->live)frequency(i,0);
 if(hard){mute(i);if(v->four)mute(i+3);v->tail=0;}else v->tail=1;
 v->live=0;v->held=0;}
/* Reclaim an inactive pair without disturbing the other active pairs. */
static void clearpair(unsigned i){unsigned p=primary(i),bit=pairbit(i);
 if(bit&&(pairmask&bit)){off(p,1);mute(p);mute(p+3);reg(creg(p,0xb0),0);reg(creg(p+3,0xb0),0);pairmask&=~bit;reg(0x104,pairmask);voice[p].four=0;voice[p+3].tail=0;}}
static void program(unsigned i,const Patch*p){
 reg(oreg(i,0x20,0),p->m);reg(oreg(i,0x20,1),p->c);reg(oreg(i,0x60,0),p->ma);reg(oreg(i,0x60,1),p->ca);
 reg(oreg(i,0x80,0),p->ms);reg(oreg(i,0x80,1),p->cs);reg(oreg(i,0xe0,0),p->mw);reg(oreg(i,0xe0,1),p->cw);}
/* Pack two-op notes into unpaired slots or an already split pair first. */
static unsigned free2(void){unsigned i,j=VOICES,score=3;
 for(i=0;i<VOICES;i++)if(!busy(i)){unsigned bit=pairbit(i),s=0;
  if(four_limit&&bit){unsigned p=primary(i),other=i==p?p+3:p;s=busy(other)?0:1;}
  if(s<score){j=i;score=s;}}return j;}
static void on(unsigned c,unsigned n,unsigned vel){unsigned i,j=VOICES,count=0,n4=0,age=0,want=0,use4=0;Voice*v;const Patch*p;
 for(i=0;i<VOICES;i++)if(voice[i].live){count++;n4+=voice[i].four;}
 want=four_limit&&c!=9;
 if(want&&n4<four_limit)for(i=0;i<6;i++)if(!busy(pairs[i])&&!busy(pairs[i]+3)){j=pairs[i];use4=1;break;}
 if(j==VOICES)j=free2();
 if(j==VOICES){for(i=0;i<VOICES;i++)if(voice[i].live&&!voice[i].held&&(j==VOICES||serial-voice[i].seq>age)){j=i;age=serial-voice[i].seq;}
  if(j==VOICES)for(i=0;i<VOICES;i++)if(voice[i].live&&(j==VOICES||serial-voice[i].seq>age)){j=i;age=serial-voice[i].seq;}
  n4-=voice[j].four;off(j,1);count--;steals++;}
 if(want&&!use4)fallback++;
 clearpair(j);off(j,1);mute(j);reg(creg(j,0xb0),0);
 if(use4){off(j+3,1);mute(j+3);reg(creg(j+3,0xb0),0);pairmask|=pairbit(j);reg(0x104,pairmask);n4++;four_notes++;}
 v=&voice[j];v->live=v->held=1;v->tail=0;v->four=use4;v->ch=c;v->note=n;v->vel=vel;v->seq=++serial;v->pitch=n;v->patchid=ch[c].prog;
 if(c==9){unsigned d=n>=GM_DRUM_FIRST&&n<=GM_DRUM_LAST?n-GM_DRUM_FIRST:(n<GM_DRUM_FIRST?0:GM_DRUMS-1);
  v->patchid=GM_PROGRAMS+d;v->pitch=drum_pitch[d];if(!used_drum[d]){used_drum[d]=1;drums_used++;}}
 else if(!used_program[v->patchid]){used_program[v->patchid]=1;programs_used++;}
 p=vp(v);if(use4){const FourPatch*f=&fourbank[v->patchid];program(j,&f->a);program(j+3,&f->b);}else program(j,p);
 pan(j);level(j);frequency(j,1);notes++;count++;
 if(count>peak)peak=count;
 if(n4>peak_four)peak_four=n4;
 if(count+n4>peak_slots)peak_slots=count+n4;
}
static void release(unsigned c,unsigned n){unsigned i,j=VOICES,age=0;for(i=0;i<VOICES;i++)if(voice[i].live&&voice[i].held&&voice[i].ch==c&&voice[i].note==n&&(j==VOICES||serial-voice[i].seq>age)){j=i;age=serial-voice[i].seq;}
 if(j!=VOICES){voice[j].held=0;if(!ch[c].sustain||c==9)off(j,0);}}
static void ctl(unsigned c,unsigned a,unsigned b){Chan*q=&ch[c];unsigned i,action=0;
 switch(a){case 7:q->vol=b;action=1;break;case 11:q->expr=b;action=1;break;case 10:q->pan=b;action=2;break;
 case 64:q->sustain=b>=64;action=3;break;case 120:action=4;break;case 123:action=5;break;
 case 121:q->expr=127;q->pan=64;q->bend=8192;q->sustain=0;q->rpnm=q->rpnl=127;action=6;break;
 case 101:q->rpnm=b;break;case 100:q->rpnl=b;break;
 case 6:if(!q->rpnm&&!q->rpnl){q->range=b>24?24:b;action=7;}break;
 case 38:if(!q->rpnm&&!q->rpnl){q->cents=b>99?99:b;action=7;}break;}
 for(i=0;i<VOICES;i++)if((voice[i].live||(action==4&&voice[i].tail))&&voice[i].ch==c){switch(action){case 1:level(i);break;case 2:pan(i);break;
 case 3:if(!q->sustain&&!voice[i].held)off(i,0);break;case 4:off(i,1);break;
 case 5:voice[i].held=0;if(!q->sustain||c==9)off(i,0);break;
 case 6:if(!voice[i].held)off(i,0);else{level(i);pan(i);frequency(i,1);}break;
 case 7:frequency(i,1);break;}}
}
static void channel_event(unsigned status,unsigned a,unsigned b){unsigned c=status&15,m=status&0xf0,i;
 switch(m){case 0x80:release(c,a);break;case 0x90:if(b)on(c,a,b);else release(c,a);break;
 case 0xb0:ctl(c,a,b);break;case 0xc0:ch[c].prog=a;break;case 0xe0:ch[c].bend=a|(b<<7);for(i=0;i<VOICES;i++)if(voice[i].live&&voice[i].ch==c)frequency(i,1);break;}
}
static void init_channels(void){unsigned i;
 for(i=0;i<16;i++){ch[i].prog=0;ch[i].vol=100;ch[i].expr=127;ch[i].pan=64;ch[i].bend=8192;ch[i].sustain=0;ch[i].rpnm=ch[i].rpnl=127;ch[i].range=2;ch[i].cents=0;}
}

#ifdef BOOK386_LIVE_MIDI
#include "../../guest/dos-midi.h"

void dos_midi_begin(int output)
{
	fd = output;
	failed = 0;
	nc = serial = pairmask = 0;
	four_limit = 0;
	for(unsigned i = 0; i < VOICES; i++) {
		voice[i].live = voice[i].held = voice[i].four = voice[i].tail = 0;
	}
	init_channels();
	sys(54, fd, 0x4f01, 0);
	reg(0x104, 0);
	reg(0xbd, 0);
	flush();
}

void dos_midi_event(unsigned status, unsigned first, unsigned second)
{
	if(fd < 0) return;
	channel_event(status, first, second);
	flush();
}
#else
static u32 start;
static u32 ticks(void){
#ifdef HOST
 return 0;
#else
 int t[4];return (u32)sys(43,(int)t,0,0);
#endif
}
static void wait_until(u32 us){u32 target=(us+5000)/10000,elapsed;int r;
 if(check||failed)return;
 while(1){elapsed=ticks()-start;if(elapsed>=target)break;
#ifndef HOST
  /* Fiwix 100Hz nanosleep: keep tv_nsec*HZ within signed 32-bit. */
  {int t[2]={0,(target-elapsed>=2)?20000000:10000000};r=sys(162,(int)t,0,0);if(r){failed=1;return;}}
#else
  r=0;(void)r;break;
#endif
 }
 if(elapsed>target+1){u32 d=elapsed-target;late++;if(d>maxlate)maxlate=d;}
}
/* Divide a 64-bit numerator by PPQN using 386 DIV (no libgcc dependency). */
static int scale(u32 d,u32 tempo,u32*rem,u32*out){u64 a=(u64)d*tempo+*rem;u32 lo=(u32)a,hi=(u32)(a>>32),q,r;
 if(hi>=ppqn)return 0;
 __asm__ volatile("divl %4":"=a"(q),"=d"(r):"a"(lo),"d"(hi),"rm"(ppqn):"cc");
 *out=q;*rem=r;return 1;
}
static int run(void){unsigned i,k;u32 tick=0,tempo=500000,rem=0,us=0,dt;
 init_channels();
 pairmask=0;reg(0x104,0);reg(0xbd,0);flush();start=ticks();
 while(!failed){k=nt;for(i=0;i<nt;i++)if(!tr[i].done&&(k==nt||tr[i].tick<tr[k].tick))k=i;if(k==nt)break;
  if(tr[k].tick!=tick){flush();if(!scale(tr[k].tick-tick,tempo,&rem,&dt)||dt>MAXUS-us)return 0;us+=dt;tick=tr[k].tick;wait_until(us);}
  if(failed)break;
  events++;if(tr[k].kind==1)channel_event(tr[k].status,tr[k].a,tr[k].b);else if(tr[k].kind==2)tempo=tr[k].tempo;else if(tr[k].kind==3){tr[k].done=1;continue;}
  if(!next(&tr[k]))return 0;
 }
 flush();duration=us;for(i=0;i<VOICES;i++)off(i,1);pairmask=0;reg(0x104,0);flush();return !failed;
}
static int mainplay(int argc,char**argv){const char*path;int ok,i;
 four_limit=4;
 for(i=1;i<argc-1;i++){if(eq(argv[i],"--check"))check=1;else if(eq(argv[i],"--2op"))four_limit=0;else if(eq(argv[i],"--max-4op"))four_limit=6;else return err("usage: midiplay [--check] [--2op|--max-4op] file.mid");}
 if(argc<2)return err("usage: midiplay [--check] [--2op|--max-4op] file.mid");
 path=argv[argc-1];
#ifdef HOST
 if(!check)return err("host build only supports --check");
#endif
 if(!load(path))return err("cannot read file (1..512 KiB)");
 if(!header())return err("invalid or unsupported SMF (type 0/1, PPQN, <=128 tracks)");
 say("Book386 MIDI A4: ");say(path);say("\n");stat("Format: ",format);stat("Tracks: ",nt);stat("PPQN: ",ppqn);
 if(!check){
#ifndef HOST
 fd=sys(5,(int)"/dev/opl3",1,0);if(fd<0)return err("cannot open /dev/opl3 (root, device present and unused)");
#endif
 say("Playing (Ctrl-C stops). GM mixed 2-op/4-op FM bank.\n");}
 ok=run();
#ifndef HOST
 if(fd>=0){sys(54,fd,0x4f01,0);sys(6,fd,0,0);}
#endif
 if(!ok)return err(failed?"OPL write or timing failure":"invalid event or duration exceeds 60 minutes");
 stat("Duration ms: ",duration/1000);stat("Events: ",events);stat("Note-ons: ",notes);stat("GM programs used: ",programs_used);stat("GM drum patches used: ",drums_used);stat("Peak voices: ",peak);stat("Four-op notes: ",four_notes);stat("Two-op melodic fallbacks: ",fallback);stat("Peak four-op voices: ",peak_four);stat("Peak hardware channels: ",peak_slots);stat("Voice steals: ",steals);stat("OPL writes: ",writes);stat("Late groups (>10ms): ",late);stat("Max lateness ticks: ",maxlate);
#ifdef HOST
 if(regs[0x104])return err("stuck pair mask");
 stat("Key transitions: ",keys);stat("Bank 1 key transitions: ",bank1keys);for(unsigned i=0;i<18;i++)if(regs[creg(i,0xb0)]&32)return err("stuck key");
#endif
 say(check?"PASS: MIDI parse and OPL register simulation\n":"PASS: playback complete\n");return 0;
}
#ifdef HOST
int main(int argc,char**argv){return mainplay(argc,argv);}
#else
void entry(unsigned int*sp){sys(1,mainplay(sp[0],(char**)(sp+1)),0,0);for(;;){}}
#endif
#endif
