#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char file[256];static unsigned pos,size;
static int wav_read(int fd,unsigned char *p,unsigned n){(void)fd;if(n>3)n=3;if(n>size-pos)n=size-pos;memcpy(p,file+pos,n);pos+=n;return n;}
#include "../guest/covox-wav.inc"
static void tag(const char *s){memcpy(file+size,s,4);size+=4;}
static void u16(unsigned n){file[size++]=n;file[size++]=n>>8;}
static void u32(unsigned n){u16(n);u16(n>>16);}
static void make(unsigned bits,unsigned ch){unsigned frame=bits/8*ch;size=pos=0;tag("RIFF");u32(0);tag("WAVE");tag("JUNK");u32(1);u16(0);tag("fmt ");u32(16);u16(1);u16(ch);u32(22050);u32(22050*frame);u16(frame);u16(bits);tag("data");u32(4*frame);memset(file+size,0,4*frame);size+=4*frame;file[4]=size-8;}
int main(void){struct wav_info w;unsigned char b[16];unsigned bits,ch;
 for(bits=8;bits<=16;bits+=8)for(ch=1;ch<=2;ch++){make(bits,ch);assert(!wav_header(0,&w));assert(w.rate==22050&&w.channels==ch&&w.bits==bits&&w.remaining==4*w.frame);assert(!wav_exact(0,b,w.remaining));}
 make(8,1);size=20;assert(wav_header(0,&w));make(8,1);file[30]=3;assert(wav_header(0,&w));make(16,2);file[50]=3;assert(wav_header(0,&w));
 {unsigned char a[]={0,255,255,255,0,0,128,128};w.frame=2;w.bits=8;w.channels=2;assert(wav_convert(a,8,&w)==4&&a[0]==128&&a[1]==255&&a[2]==0&&a[3]==128);}
 {unsigned char a[]={0,128,0,128,255,127,255,127,0,128,255,127,0,0,0,0};w.frame=4;w.bits=16;w.channels=2;assert(wav_convert(a,16,&w)==4&&a[0]==0&&a[1]==255&&a[2]==127&&a[3]==128);}
 puts("PASS: streaming WAV header, odd chunk padding, short reads, malformed formats and PCM conversion");return 0;}
