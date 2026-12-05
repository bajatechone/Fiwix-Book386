/* Host-side actual player CLI/stream path with a mocked Covox device. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#define COVOX_HOST_TEST 1
#include "../guest/covoxplay.c"
static FILE *source,*result; static unsigned actual,clockmode,configured,closed;
static unsigned max_read,fragment;
static int sys(int n,long a,long b,long c){
 switch(n){
 case 3:
  assert(a==10);
  if((unsigned)c>max_read)max_read=c;
  if(fragment&&(unsigned)c>fragment)c=fragment;
  return fread((void*)b,1,c,source);
 case 4: if(a==1)return c;if(a==11){assert(c<=4096);actual+=c;return fwrite((void*)b,1,c,result);}abort();
 case 5: if(!strcmp((const char*)a,"/dev/covox")){return 11;}source=fopen((const char*)a,"rb");return source?10:-1;
 case 6: if(a==10&&source){fclose(source);source=NULL;}if(a==11)closed++;return 0;
 case 54: assert(a==11); switch(b){case COVOX_RATE:configured=c;return c;case COVOX_CLOCK:clockmode=c;return 0;case COVOX_PIO_WINDOW:if(c==COVOX_PIO_COMPACT)assert(clockmode);return 0;case COVOX_PIO_TRACE:assert(clockmode);return 0;case COVOX_DIVISOR:return (1193182+configured/2)/configured;case COVOX_PLAYED:case COVOX_IRQS:return actual;case COVOX_ELAPSED:return 600;default:return 0;}
 default:abort();
 }
}
int main(int argc,char **argv){
 int rc;
 const char *fragment_env=getenv("COVOX_MOCK_FRAGMENT");
 const char *read_env=getenv("COVOX_MOCK_MAX_READ");
 assert(argc>=4);
 if(fragment_env)fragment=strtoul(fragment_env,NULL,10);
 result=fopen(argv[1],"wb");assert(result);
 rc=run(argc-2,argv+2);
 if(source)fclose(source);
 fclose(result);
 if(read_env)assert(max_read==strtoul(read_env,NULL,10));
 fprintf(stderr,"rc=%d rate=%u pit=%u bytes=%u close=%u max_read=%u\n",rc,configured,clockmode,actual,closed,max_read);
 return rc;
}
