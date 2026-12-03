#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
static int wav_read(int f,unsigned char *p,unsigned n){(void)f;(void)p;(void)n;return 0;}
#include "../guest/covox-wav.inc"
#include "../guest/covox-resample.inc"
int main(void){unsigned rates[]={8192,11025,16000,22050,44100,48000};unsigned i,j,ch,bits,vol,dith,seq=0;
 for(i=0;i<6;i++)for(j=0;j<i;j++)for(ch=1;ch<=2;ch++)for(bits=8;bits<=16;bits+=8)for(vol=50;vol<=100;vol+=50)for(dith=0;dith<=1;dith++){
  struct wav_info w={rates[i],ch,bits,ch*bits/8,0};struct resampler a={rates[i],rates[j],0,0,vol,dith,1},b=a;
  unsigned char input[4096],buf[4096],expect[1024],got[1024];unsigned k,n=1001,pos=0,ne=0,ng=0;
  for(k=0;k<n*w.frame;k++)input[k]=(unsigned char)(k*31U+k/7U+seq);
  for(k=0;k<n;k++)ne+=rs_push(&a,rs_mono16(input+k*w.frame,&w),expect+ne);
  while(pos<n){unsigned count=1+(pos*13U+seq)%57U;if(count>n-pos)count=n-pos;memcpy(buf,input+pos*w.frame,count*w.frame);unsigned out=rs_block(buf,count*w.frame,&w,&b);memcpy(got+ng,buf,out);ng+=out;pos+=count;}
  assert(ne==ng&&!memcmp(expect,got,ne)&&a.filled==b.filled&&a.sum==b.sum&&a.rng==b.rng);seq++;
 }
 printf("PASS: %u fragmented stereo/mono PCM streams, odd input boundaries, volume and dither\n",seq);return 0;}
