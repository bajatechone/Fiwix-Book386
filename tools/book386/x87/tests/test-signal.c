#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../../../../include/fiwix/math387-signal.h"
int main(void){struct math387_state live,saved[32],orig,inner;unsigned int valid=0;
 memset(&orig,0,sizeof(orig));orig.initialized=1;orig.cw=0x37f;orig.sig[0]=0xf000000000000000ULL;orig.exp[0]=0x4000;orig.top=0;orig.used=1;orig.tag=0xfffc;orig.sw=0x8084;
 live=orig;math387_signal_save(&live,saved,&valid,10);assert(!live.initialized&&valid==512);
 memset(&inner,0,sizeof(inner));inner.initialized=1;inner.cw=0x77f;inner.top=3;inner.used=8;live=inner;
 math387_signal_save(&live,saved,&valid,12);assert(!live.initialized&&valid==(512|2048));
 assert(math387_signal_restore(&live,saved,&valid,12));assert(!memcmp(&live,&inner,sizeof(live)));
 assert(!math387_signal_restore(&live,saved,&valid,12));assert(!math387_signal_restore(&live,saved,&valid,0));assert(!math387_signal_restore(&live,saved,&valid,32));
 assert(math387_signal_restore(&live,saved,&valid,10));assert(!memcmp(&live,&orig,sizeof(live))&&!valid);
 puts("PASS software FPU signal snapshot, nested distinct signals, pending status and invalid restore guards");return 0;}
