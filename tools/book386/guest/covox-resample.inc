/* C7C: integer PCM box integration. MIT, same license as covoxplay.
 * Each source frame occupies 'out_rate' time units; each output frame
 * integrates exactly 'in_rate' units. No floating point or 64-bit math.
 * State persists across read boundaries. The fractional tail is discarded.
 * For rates <=48000, 65535*48000 fits in uint32. Box filter is a cheap
 * anti-aliasing approximation, not a brick-wall lowpass. */
struct resampler {unsigned in_rate,out_rate,filled,sum,volume,dither,rng;};
static unsigned rs_rand(struct resampler *r){unsigned x=r->rng;x^=x<<13;x^=x>>17;x^=x<<5;r->rng=x;return x;}
static inline __attribute__((always_inline)) unsigned char rs_quantize(struct resampler *r,unsigned sample){
 int v;
 if(r->volume==100&&!r->dither)return (unsigned char)(sample>>8);
 v=(int)sample-32768;
 if(r->volume!=100) v=v*(int)r->volume/100;
 if(r->dither&&r->volume){int a=(int)(rs_rand(r)&255),b=(int)(rs_rand(r)&255);v+=a-b;}
 v+=32768;if(v<0)v=0;if(v>65535)v=65535;return (unsigned char)((unsigned)v>>8);
}
/* Caller supplies one unsigned 16-bit mono frame. Downsampling only, so at
 * most one output byte per input frame. Return 1 iff a sample is emitted. */
static inline __attribute__((always_inline)) int rs_push(struct resampler *r,unsigned s,unsigned char *out){
 unsigned need=r->in_rate-r->filled, take=r->out_rate;
 if(take<need){r->sum+=s*take;r->filled+=take;return 0;}
 r->sum+=s*need;
 *out=rs_quantize(r,(r->sum+r->in_rate/2)/r->in_rate);
 take-=need;r->filled=take;r->sum=s*take;return 1;
}
static inline __attribute__((always_inline)) unsigned rs_mono16(const unsigned char *p,const struct wav_info *w){
 unsigned l,h;
 if(w->bits==8){l=(unsigned)p[0]<<8;if(w->channels==1)return l;return (l+((unsigned)p[1]<<8))>>1;}
 l=wav_u16(p)^32768U;if(w->channels==1)return l;h=wav_u16(p+2)^32768U;return (l+h)>>1;
}

/* Common stereo PCM path. Signed word loads, one add and a shift; no
 * format branches per frame. Preserve the original average rounding. */
static inline __attribute__((always_inline)) unsigned rs_stereo16(const unsigned char *p){
 int a,b;
#if defined(__i386__) || defined(__x86_64__)
 __asm__("movswl (%2),%0; movswl 2(%2),%1" : "=&r"(a),"=&r"(b) : "r"(p) : "memory");
#else
 a=(int)(wav_u16(p)^32768U)-32768;b=(int)(wav_u16(p+2)^32768U)-32768;
#endif
 return (unsigned)(a+b+65536)>>1;
}
/* 8192 Hz common path: use shift instead of per-input multiplication. */
static inline __attribute__((always_inline)) int rs_push_8192(struct resampler *r,unsigned s,unsigned char *out){
 unsigned need=r->in_rate-r->filled;
 if(8192U<need){r->sum+=s<<13;r->filled+=8192U;return 0;}
 r->sum+=s*need;*out=rs_quantize(r,(r->sum+r->in_rate/2)/r->in_rate);
 r->filled=8192U-need;r->sum=s*r->filled;return 1;
}
/* 44.1 kHz stereo -> 8192 Hz: constant divisors and register-local
 * accumulation for the common unscaled path. Same exact box integration. */
static unsigned rs_44100_8192_plain(unsigned char *p,unsigned len,struct resampler *r){
 unsigned j,out=0,fill=r->filled,sum=r->sum;
 for(j=0;j<len;j+=4){unsigned s=rs_stereo16(p+j),need=44100U-fill;
  if(8192U<need){sum+=s<<13;fill+=8192U;}
  else{sum+=s*need;p[out++]=(unsigned char)(((sum+22050U)/44100U)>>8);fill=8192U-need;sum=s*fill;}
 }
 r->filled=fill;r->sum=sum;return out;
}
static unsigned rs_block(unsigned char *p,unsigned len,const struct wav_info *w,struct resampler *r){
 unsigned j=0,out=0;
 if(w->rate==r->out_rate&&r->volume==100&&!r->dither)return wav_convert(p,len,w);
 if(w->bits==16&&w->channels==2){
  if(w->rate==44100U&&r->out_rate==8192U&&r->volume==100&&!r->dither)return rs_44100_8192_plain(p,len,r);
  if(w->rate==2*r->out_rate&&!r->filled){
   /* Quantizer selection outside the hot loop; preserve exact rounding. */
   if(r->volume==100&&!r->dither){
    for(;j+8<=len;j+=8){unsigned a=rs_stereo16(p+j),b=rs_stereo16(p+j+4);p[out++]=(unsigned char)((a+b+1)>>9);}
   }else{
    for(;j+8<=len;j+=8){unsigned a=rs_stereo16(p+j),b=rs_stereo16(p+j+4);p[out++]=rs_quantize(r,(a+b+1)>>1);}
   }
   /* Do not drop a trailing unpaired frame. Carry it into the next read. */
   for(;j<len;j+=4)out+=rs_push(r,rs_stereo16(p+j),p+out);
  }else if(w->rate==r->out_rate){for(;j<len;j+=4)p[out++]=rs_quantize(r,rs_stereo16(p+j));}
  else if(r->out_rate==8192){for(;j<len;j+=4)out+=rs_push_8192(r,rs_stereo16(p+j),p+out);}
  else {for(;j<len;j+=4)out+=rs_push(r,rs_stereo16(p+j),p+out);}
 }else if(w->rate==r->out_rate){for(;j<len;j+=w->frame)p[out++]=rs_quantize(r,rs_mono16(p+j,w));}
 else if(w->rate==2*r->out_rate&&!r->filled){
  for(;j+2*w->frame<=len;j+=2*w->frame){unsigned a=rs_mono16(p+j,w),b=rs_mono16(p+j+w->frame,w);p[out++]=rs_quantize(r,(a+b+1)>>1);}
  for(;j<len;j+=w->frame)out+=rs_push(r,rs_mono16(p+j,w),p+out);
 }
 else {for(;j<len;j+=w->frame)out+=rs_push(r,rs_mono16(p+j,w),p+out);}
 return out;
}
