/* Host-only execution of the identical ELF32 x87 byte sequences, relocating
 * only absolute data operands to the mock process memory. No actual kernel. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <fiwix/process.h>
#include <fiwix/sigcontext.h>
#include "mock-data.inc"
static struct proc p;
struct proc *current=&p;
static unsigned char code[4096] __attribute__((aligned(4096))), data[4096] __attribute__((aligned(4096)));
static unsigned int addr(void *x){uintptr_t a=(uintptr_t)x;if(a>0xffffffffU)abort();return a;}
int compat386_user_page_ready(unsigned int a,int w){return (a>=addr(code)&&a<addr(code)+sizeof code&&!w)||(a>=addr(data)&&a<addr(data)+sizeof data);}
int compat386_prepare_user_page(unsigned int a,int w,struct sigcontext *s){(void)s;return !compat386_user_page_ready(a,w);}
extern int math387_emulate(struct sigcontext *);
static void put32(unsigned char *p,unsigned int v){memcpy(p,&v,4);}
int main(void){struct sigcontext s;unsigned int n;memset(&s,0,sizeof s);s.cs=0x1b;s.ds=s.es=s.fs=s.gs=s.oldss=0x23;s.eflags=0x202;
 for(n=0;n<sizeof cap_cases/sizeof cap_cases[0];n++){
  unsigned int i=0,j,a,off,end;int bad=0;const struct cap_case *c=&cap_cases[n];
  memset(&p,0,sizeof p);memcpy(data,cap_data,sizeof cap_data);memset(code,0x90,sizeof code);
  code[0]=0xdb;code[1]=0xe3;memcpy(code+2,c->p,c->n);end=2+c->n;code[end]=0xdd;code[end+1]=0x35;put32(code+end+2,addr(data)+CAP_REC+4);end+=6;
  i=2;while(i<end-6){j=i;if(code[j]==0x66)j++;if(code[j]==0x9b){i=j+1;continue;}
   if(code[j]>=0xd8&&code[j]<=0xdf){if(code[j+1]<0xc0){if((code[j+1]&0xc7)!=5)abort();memcpy(&a,code+j+2,4);if(a<CAP_DATA_VMA||a>=CAP_DATA_VMA+sizeof cap_data)abort();put32(code+j+2,addr(data)+a-CAP_DATA_VMA);i=j+6;}else i=j+2;}
   else if(code[i]==0x66&&code[j]==0xa3){memcpy(&a,code+j+1,4);if(a!=CAP_DATA_VMA+CAP_PAYLOAD)abort();put32(code+j+1,addr(data)+CAP_PAYLOAD);i=j+5;}
   else{fprintf(stderr,"unsupported fixture byte %02x case %u\n",code[j],n+1);abort();}
  }
  s.eip=addr(code);while((off=s.eip-addr(code))<end){if(code[off]==0x66&&code[off+1]==0xa3){unsigned short ax=s.eax;memcpy(data+CAP_PAYLOAD,&ax,2);s.eip+=6;continue;}
   a=s.eip;int r=math387_emulate(&s);if(r!=1||s.eip<=a||s.eip>addr(code)+end){fprintf(stderr,"mock case %u failed r=%d offset=%u\n",n+1,r,off);bad=1;break;}}
  if(!bad){put32(data+CAP_REC,n+1);if(fwrite(data+CAP_REC,220,1,stdout)!=1)return 2;}
 }
 return 0;
}
