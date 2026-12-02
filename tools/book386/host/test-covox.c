#include <assert.h>
#include <stdio.h>
#include <string.h>
#define COVOX_COPY memcpy
#include "../covox.h"
#include "../covox-core.inc"
static unsigned int covox_enqueue(struct covox_stream *s,const unsigned char *b,unsigned int n){n=covox_reserve(s,n);covox_copy(s,s->head,b,n);covox_publish(s,n);return n;}
int main(void){struct covox_stream s;unsigned char b[256];unsigned i,j,k=0;
 covox_clear(&s);assert(covox_sample(&s)==-1);assert(covox_rtc_rate(8192)==3&&covox_rtc_rate(4096)==4&&covox_rtc_rate(2048)==5&&covox_rtc_rate(8000)<0);
 for(i=0;i<256;i++)b[i]=i;
 for(j=0;j<COVOX_CAPACITY/256;j++)assert(covox_enqueue(&s,b,256)==256);
 assert(covox_used(&s)==COVOX_CAPACITY&&!covox_enqueue(&s,b,1));s.running=1;
 for(j=0;j<100;j++){for(i=0;i<127;i++)assert(covox_sample(&s)==(int)(k++&255));assert(covox_enqueue(&s,b+(k-127)%256,0)==0);/* refill matching original stream */
 for(i=0;i<127;i++)b[i]=(k-127+i)&255;assert(covox_enqueue(&s,b,127)==127);assert(covox_used(&s)==COVOX_CAPACITY);}
 for(i=0;i<COVOX_CAPACITY;i++)assert(covox_sample(&s)==(int)(k++&255));
 assert(s.tail==k&&covox_used(&s)==0);assert(covox_sample(&s)==128&&s.underrun==1);s.eof=1;assert(covox_sample(&s)==128&&s.underrun==1);covox_clear(&s);assert(!covox_used(&s)&&!s.running&&!s.eof&&!s.tail);
 /* Reservation remains invisible while IRQ consumes old committed data. */
 s.running=1;s.head=s.tail=COVOX_CAPACITY-3;
 for(i=0;i<256;i++)b[i]=i;
 assert(covox_enqueue(&s,b,128)==128);
 assert(covox_reserve(&s,128)==128);covox_copy(&s,s.head,b+128,128);
 for(i=0;i<128;i++)assert(covox_sample(&s)==(int)i);
 assert(covox_used(&s)==0&&covox_sample(&s)==128);
 covox_publish(&s,128);
 for(i=128;i<256;i++)assert(covox_sample(&s)==(int)i);
 assert(!covox_used(&s)&&s.tail==COVOX_CAPACITY-3+256&&s.underrun==1);
 puts("PASS: RTC rates, queue capacity, wraparound, order, underrun silence, EOF and reset");return 0;}
