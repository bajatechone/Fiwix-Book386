/* Convert a byte stream to the existing Covox ring. Distributed under the Fiwix License. */
struct oss_pcm {
	unsigned int in_rate, bits, channels, fragment;
	unsigned int filled, sum, partial;
	unsigned char frame[4];
};

static unsigned int oss_frame_size(const struct oss_pcm *s)
{
	return (s->bits >> 3) * s->channels;
}

static unsigned int oss_output_count(const struct oss_pcm *s, unsigned int bytes,
				     unsigned int out_rate)
{
	unsigned int frames = (s->partial + bytes) / oss_frame_size(s);
	return (s->filled + frames * out_rate) / s->in_rate;
}

/* PCM volume is Q8, rounded once when the mixer is changed. */
static __inline__ unsigned char oss_sample(unsigned int sample, unsigned int gain)
{
	if(gain == 256) return sample >> 8;
	return (32768 + ((int)sample - 32768) * (int)gain / 256) >> 8;
}

static __inline__ __attribute__((always_inline)) void oss_convert_frames(
	struct oss_pcm *s, const unsigned char *p, unsigned int frames,
	unsigned int in_rate, unsigned int out_rate, unsigned int bits,
	unsigned int channels, unsigned int gain, unsigned char *ring, unsigned int *head)
{
	unsigned int sample, value, position = *head, filled = s->filled, sum = s->sum;
	unsigned int stride = (bits >> 3) * channels;

	/* The fixed 2:1 stereo loop uses the same rounding as covoxplay. */
	if(bits == 16 && channels == 2 && in_rate == 2 * out_rate && !filled) {
		for(; frames >= 2; frames -= 2, p += 8) {
			value = (pcm_s16_stereo(p) + pcm_s16_stereo(p + 4) + 1) >> 1;
			ring[position++ & (COVOX_CAPACITY - 1)] = oss_sample(value, gain);
		}
	}
	for(; frames; frames--, p += stride) {
		sample = pcm_mono16(p, bits, channels);
		if(!pcm_integrate(sample, in_rate, out_rate, &filled, &sum, &value)) continue;
		ring[position++ & (COVOX_CAPACITY - 1)] = oss_sample(value, gain);
		/* The sole upsampling range is 8000..8191 -> 8192 Hz. */
		if(out_rate > in_rate && filled >= in_rate) {
			ring[position++ & (COVOX_CAPACITY - 1)] = oss_sample(sample, gain);
			filled -= in_rate;
			sum = filled * sample;
		}
	}
	s->filled = filled;
	s->sum = sum;
	*head = position;
}

static unsigned int oss_convert(struct oss_pcm *s, const unsigned char *p, unsigned int count,
				unsigned int out_rate, unsigned int gain,
				unsigned char *ring, unsigned int head)
{
	unsigned int position = head, stride = oss_frame_size(s), frames;

	if(s->partial) {
		while(count && s->partial < stride) {
			s->frame[s->partial++] = *p++;
			count--;
		}
		if(s->partial < stride) return 0;
		oss_convert_frames(s, s->frame, 1, s->in_rate, out_rate,
				   s->bits, s->channels, gain, ring, &position);
		s->partial = 0;
	}
	frames = count / stride;
	if(s->bits == 16 && s->channels == 2 && s->in_rate == 44100) {
		if(out_rate == 8192) {
			oss_convert_frames(s, p, frames, 44100, 8192, 16, 2, gain, ring, &position);
		} else {
			oss_convert_frames(s, p, frames, 44100, 22050, 16, 2, gain, ring, &position);
		}
	} else {
		oss_convert_frames(s, p, frames, s->in_rate, out_rate,
				   s->bits, s->channels, gain, ring, &position);
	}
	p += frames * stride;
	count -= frames * stride;
	while(count--) s->frame[s->partial++] = *p++;
	return position - head;
}
