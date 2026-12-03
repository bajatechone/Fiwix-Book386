#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static int wav_read(int f,unsigned char *p,unsigned n){(void)f;(void)p;(void)n;return 0;}
#include "../guest/covox-wav.inc"
#include "../guest/covox-resample.inc"
static void test(unsigned in,unsigned out){
 unsigned n=100013, count=0,i;uint64_t acc=0;unsigned fill=0;unsigned char b;
 struct resampler r={in,out,0,0,100,0,1};
 for(i=0;i<n;i++){
  unsigned s=(i*7919u+12345u)&65535, need=in-fill, got=rs_push(&r,s,&b);
  if(out<need){assert(!got);acc+=(uint64_t)s*out;fill+=out;}
  else{unsigned tail=out-need;unsigned expected=(unsigned)((acc+(uint64_t)s*need+in/2)/in)>>8;assert(got&&b==expected);count++;acc=(uint64_t)s*tail;fill=tail;}
  assert(r.sum==acc&&r.filled==fill);
 }
 assert(count==(uint64_t)n*out/in);
}
int main(void){unsigned rates[]={2048,4096,8192,11025,16000,22050,32000,44100,48000};unsigned i,j;struct wav_info w={44100,2,16,4,0};unsigned char p[]={0,128,255,127};struct resampler r={44100,22050,0,0,100,0,1};unsigned char b;
 for(i=0;i<9;i++)for(j=0;j<=i;j++)test(rates[i],rates[j]);
 assert(rs_mono16(p,&w)==32767);assert(!rs_push(&r,0,&b));assert(rs_push(&r,65535,&b)&&b==128);
 r.volume=0;assert(rs_quantize(&r,0)==128&&rs_quantize(&r,65535)==128);r.volume=50;assert(rs_quantize(&r,0)==64&&rs_quantize(&r,65535)==191);
 r.dither=1;r.volume=100;for(i=0;i<10000;i++){assert(rs_quantize(&r,0)<=1);assert(rs_quantize(&r,65535)>=254);}
 puts("PASS: 45 rate pairs, exact rational sample count/weighted integration, stereo downmix, volume and dither bounds");return 0;}
