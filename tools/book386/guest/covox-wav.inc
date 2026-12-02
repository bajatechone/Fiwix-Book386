/* Streaming RIFF/WAVE reader, no malloc or FPU; MIT. The caller supplies
 * wav_read() with read(2) semantics. Only integer PCM, 8 or 16-bit, 1/2 ch. */
struct wav_info {unsigned rate, channels, bits, frame, remaining;};
static unsigned wav_u16(const unsigned char *p){return p[0]|((unsigned)p[1]<<8);}
static unsigned wav_u32(const unsigned char *p){return wav_u16(p)|(wav_u16(p+2)<<16);}
static int wav_tag(const unsigned char *p,const char *s){return p[0]==s[0]&&p[1]==s[1]&&p[2]==s[2]&&p[3]==s[3];}
static int wav_exact(int fd,unsigned char *p,unsigned n){while(n){int r=wav_read(fd,p,n);if(r<=0||(unsigned)r>n)return -1;n-=r;p+=r;}return 0;}
static int wav_skip(int fd,unsigned n){unsigned char tmp[256];while(n){unsigned k=n>sizeof(tmp)?sizeof(tmp):n;if(wav_exact(fd,tmp,k))return -1;n-=k;}return 0;}
static int wav_header(int fd,struct wav_info *w){unsigned char b[16];unsigned left,n,padded;int format=0;
 if(wav_exact(fd,b,12)||!wav_tag(b,"RIFF")||!wav_tag(b+8,"WAVE"))return -1;
 left=wav_u32(b+4);if(left<4||left>0x7fffffffU)return -1;left-=4;
 while(left>=8){if(wav_exact(fd,b,8))return -1;left-=8;n=wav_u32(b+4);if(n>left)return -1;padded=n+(n&1);if(padded>left)return -1;
  if(wav_tag(b,"fmt ")){if(format||n<16||wav_exact(fd,b,16)||wav_u16(b)!=1)return -1;
   w->channels=wav_u16(b+2);w->rate=wav_u32(b+4);w->bits=wav_u16(b+14);
   if((w->channels!=1&&w->channels!=2)||(w->bits!=8&&w->bits!=16)||!w->rate||w->rate>44100)return -1;
   w->frame=w->channels*(w->bits/8);if(wav_u16(b+12)!=w->frame||wav_u32(b+8)!=w->rate*w->frame)return -1;
   if(wav_skip(fd,padded-16))return -1;format=1;
  }else if(wav_tag(b,"data")){if(!format||!n||n%w->frame)return -1;w->remaining=n;return 0;}
  else if(wav_skip(fd,padded))return -1;
  left-=padded;
 }return -1;
}
/* In-place conversion from interleaved frames to unsigned mono. Average
 * at original precision before quantizing; no clipping or signed shifts. */
static unsigned wav_convert(unsigned char *p,unsigned n,const struct wav_info *w){unsigned i,out=n/w->frame;const unsigned char *q=p;
 if(w->frame==1)return out;
 if(w->bits==8){for(i=0;i<out;i++,q+=2)p[i]=((unsigned)q[0]+q[1]+1)>>1;}
 else if(w->channels==1){for(i=0;i<out;i++,q+=2)p[i]=q[1]^128;}
 else{for(i=0;i<out;i++,q+=4)p[i]=((wav_u16(q)^32768U)+(wav_u16(q+2)^32768U))>>9;}
 return out;
}
