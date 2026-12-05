#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <fiwix/covox.h>
#include <fiwix/pcm-sample.h>
#include "covox-oss-pcm.inc"

/* Independent overlap integral on a finite input. */
static unsigned int reference(const unsigned char *input, unsigned int in_rate,
	unsigned int out_rate, unsigned int bits, unsigned int channels, unsigned int output)
{
	unsigned int left = output * in_rate, right = left + in_rate, sum = 0;
	const unsigned int stride = (bits / 8) * channels;
	for(; left < right;) {
		unsigned int next = (left / out_rate + 1) * out_rate;
		const unsigned char *p = input + left / out_rate * stride;
		unsigned int a = bits == 8 ? (unsigned int)p[0] * 256 : pcm_u16le(p) ^ 32768;
		if(channels == 2) {
			unsigned int b = bits == 8 ? (unsigned int)p[1] * 256 : pcm_u16le(p + 2) ^ 32768;
			a = (a + b) / 2;
		}
		if(next > right) next = right;
		sum += a * (next - left);
		left = next;
	}
	return ((sum + in_rate / 2) / in_rate) >> 8;
}

int main(void)
{
	static const unsigned int rates[] = {8000, 8192, 11025, 22050, 44100, 48000};
	unsigned char input[4004], ring[COVOX_CAPACITY];
	unsigned int r, bits, channels, output_rate, k, cases = 0;
	for(k = 0; k < sizeof(input); k++) input[k] = k * 31U + k / 7U;
	for(r = 0; r < sizeof(rates) / sizeof(rates[0]); r++) {
		for(channels = 1; channels <= 2; channels++) {
			for(bits = 8; bits <= 16; bits += 8) {
				for(output_rate = 8192; output_rate <= 22050; output_rate += 13858) {
					struct oss_pcm s = { .in_rate = rates[r], .bits = bits,
							     .channels = channels };
					const unsigned int start = COVOX_CAPACITY - 3;
					unsigned int pos = 0, count = 0, length = 1001 * oss_frame_size(&s);
					if(output_rate == 22050 && rates[r] < 22050) continue;
					while(pos < length) {
						unsigned int chunk = 1 + pos % 113;
						unsigned int expected;
						if(chunk > length - pos) chunk = length - pos;
						expected = oss_output_count(&s, chunk, output_rate);
						assert(oss_convert(&s, input + pos, chunk, output_rate, 256,
								   ring, start + count) == expected);
						count += expected;
						pos += chunk;
					}
					assert(!s.partial && count == 1001 * output_rate / rates[r]);
					for(k = 0; k < count; k++)
						assert(ring[(start + k) & (COVOX_CAPACITY - 1)] ==
						       reference(input, rates[r], output_rate, bits, channels, k));
					cases++;
				}
			}
		}
	}
	assert(oss_sample(0, 0) == 128 && oss_sample(65535, 256) == 255);
	assert(oss_sample(0, 128) == 64 && oss_sample(65535, 128) == 191);
	printf("PASS %u OSS PCM rate/format cases, split input frames, ring wrap and gain\n", cases);
	return 0;
}
