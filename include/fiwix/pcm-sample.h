/* Covox integer PCM conversion primitives shared by playback paths. MIT. */
#ifndef _FIWIX_PCM_SAMPLE_H
#define _FIWIX_PCM_SAMPLE_H

static __inline__ unsigned int pcm_u16le(const unsigned char *p)
{
	return p[0] | ((unsigned int)p[1] << 8);
}

static __inline__ __attribute__((always_inline)) unsigned int pcm_s16_stereo(const unsigned char *p)
{
	int left, right;
#if defined(__i386__) || defined(__x86_64__)
	__asm__("movswl (%2),%0; movswl 2(%2),%1"
		: "=&r"(left), "=&r"(right) : "r"(p) : "memory");
#else
	left = (int)(pcm_u16le(p) ^ 32768U) - 32768;
	right = (int)(pcm_u16le(p + 2) ^ 32768U) - 32768;
#endif
	return (unsigned int)(left + right + 65536) >> 1;
}

static __inline__ __attribute__((always_inline)) unsigned int pcm_mono16(const unsigned char *p,
									     unsigned int bits, unsigned int channels)
{
	if(bits == 8) {
		if(channels == 1) return (unsigned int)p[0] << 8;
		return ((unsigned int)p[0] + p[1]) << 7;
	}
	if(channels == 1) return pcm_u16le(p) ^ 32768U;
	return pcm_s16_stereo(p);
}

/* Integrate one source frame. A caller allowing upsampling consumes any full
 * extra output interval remaining in filled, then retains the fractional tail. */
static __inline__ __attribute__((always_inline)) int pcm_integrate(unsigned int sample,
	unsigned int in_rate, unsigned int out_rate, unsigned int *filled,
	unsigned int *sum, unsigned int *out)
{
	unsigned int need = in_rate - *filled;
	if(out_rate < need) {
		*sum += sample * out_rate;
		*filled += out_rate;
		return 0;
	}
	*out = (*sum + sample * need + in_rate / 2) / in_rate;
	*filled = out_rate - need;
	*sum = sample * *filled;
	return 1;
}

#endif
