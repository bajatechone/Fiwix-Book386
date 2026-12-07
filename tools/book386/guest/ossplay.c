/* Static i386 OSS exerciser and raw 44.1 kHz stereo player. MIT. */
#include "../../../include/fiwix/oss.h"

#define READ_ONLY 0
#define WRITE_ONLY 1
#define READ_WRITE 2
#define F_EAGAIN 11
#define F_EBADF 9
#define F_EBUSY 16
#define F_EINVAL 22

static unsigned char buffer[16384];

static int sc(int number, long a, long b, long c)
{
	int result;
	__asm__ volatile("int $0x80" : "=a"(result)
			 : "0"(number), "b"(a), "c"(b), "d"(c) : "memory", "cc");
	return result;
}

static void say(const char *s)
{
	unsigned int n = 0;
	while(s[n]) n++;
	sc(4, 1, (long)s, n);
}

static void number(unsigned int n)
{
	char digits[12];
	unsigned int end = sizeof(digits) - 1, i = end;
	digits[i] = 0;
	do { digits[--i] = '0' + n % 10; n /= 10; } while(n);
	say(digits + i);
}

static int fail(const char *field, int rc)
{
	say("FAIL OSS "); say(field); say(" code ");
	if(rc < 0) { say("-"); number(-rc); }
	else number(rc);
	say("\n");
	return 1;
}

static int io(int fd, unsigned int cmd, void *arg)
{
	return sc(54, fd, cmd, (long)arg);
}

static int set(int fd, unsigned int cmd, int requested)
{
	int result = io(fd, cmd, &requested);
	return result < 0 ? result : requested;
}

static int setup(int fd)
{
	int rc;
	rc = set(fd, SNDCTL_DSP_SETFMT, AFMT_S16_LE);
	if(rc != AFMT_S16_LE) return fail("signed 16-bit", rc);
	rc = set(fd, SNDCTL_DSP_CHANNELS, 2);
	if(rc != 2) return fail("stereo", rc);
	rc = set(fd, SNDCTL_DSP_SPEED, 44100);
	if(rc != 44100) return fail("44100 Hz", rc);
	return 0;
}

static int same(const char *a, const char *b)
{
	while(*a && *a == *b) { a++; b++; }
	return *a == *b;
}

static int check(void)
{
	struct oss_buf_info space;
	int dsp, mixer, rc, i;

	mixer = sc(5, (long)"/dev/mixer", READ_ONLY, 0);
	if(mixer < 0) return fail("open mixer read only", mixer);
	rc = set(mixer, SOUND_MIXER_WRITE_PCM, 0);
	if(rc != -F_EBADF) return fail("mixer write permissions", rc);
	sc(6, mixer, 0, 0);
	mixer = sc(5, (long)"/dev/mixer", READ_WRITE, 0);
	if(mixer < 0) return fail("open mixer", mixer);
	rc = set(mixer, SOUND_MIXER_READ_DEVMASK, 0);
	if(rc != SOUND_MASK_PCM) return fail("mixer mask", rc);
	rc = set(mixer, SOUND_MIXER_WRITE_PCM, 0x4b4b);
	if(rc != 0x4b4b) return fail("PCM volume", rc);
	rc = set(mixer, SOUND_MIXER_READ_PCM, 0);
	if(rc != 0x4b4b) return fail("read volume", rc);
	rc = set(mixer, SOUND_MIXER_WRITE_PCM, 0x6464);
	if(rc != 0x6464) return fail("restore volume", rc);
	sc(6, mixer, 0, 0);

	dsp = sc(5, (long)"/dev/dsp", WRITE_ONLY, 0);
	if(dsp < 0) return fail("open DSP", dsp);
	rc = sc(5, (long)"/dev/covox", WRITE_ONLY, 0);
	if(rc != -F_EBUSY) return fail("exclusive native queue", rc);
	rc = set(dsp, SOUND_PCM_READ_RATE, 0);
	if(rc != 8192) return fail("default input rate", rc);
	rc = set(dsp, SOUND_PCM_READ_CHANNELS, 0);
	if(rc != 1) return fail("default channel count", rc);
	rc = set(dsp, SNDCTL_DSP_SETFMT, AFMT_QUERY);
	if(rc != AFMT_U8) return fail("default encoding", rc);
	rc = set(dsp, SNDCTL_DSP_GETFMTS, 0);
	if(rc != (AFMT_U8 | AFMT_S16_LE)) return fail("formats mask", rc);
	rc = set(dsp, SNDCTL_DSP_SETFMT, 0x01);
	if(rc != -F_EINVAL) return fail("unsupported format", rc);
	rc = set(dsp, SNDCTL_DSP_SETFRAGMENT, (4 << 16) | 10);
	if(rc < 0 || (rc & 0xffff) != 10) return fail("fragment size", rc);
	rc = io(dsp, SNDCTL_DSP_GETOSPACE, &space);
	if(rc || space.fragsize != 1024 || space.fragments != space.fragstotal ||
	   space.bytes < space.fragsize * space.fragments) return fail("output buffer", rc);
	if(setup(dsp)) return 1;
	rc = sc(4, dsp, (long)buffer, 3);
	if(rc != 3) return fail("partial frame write", rc);
	rc = io(dsp, SNDCTL_DSP_SYNC, 0);
	if(rc != -F_EINVAL) return fail("partial frame drain", rc);
	rc = sc(4, dsp, (long)buffer + 3, 1);
	if(rc != 1) return fail("complete split frame", rc);
	if(io(dsp, SNDCTL_DSP_RESET, 0)) return fail("reset", 1);
	rc = set(dsp, SOUND_PCM_READ_BITS, 0);
	if(rc != 16) return fail("reset preserves format", rc);
	sc(6, dsp, 0, 0);

	dsp = sc(5, (long)"/dev/dsp", WRITE_ONLY, 0);
	if(dsp < 0) return fail("reopen DSP", dsp);
	if(set(dsp, SNDCTL_DSP_SPEED, 8192) != 8192 ||
	   io(dsp, SNDCTL_DSP_NONBLOCK, 0)) return fail("nonblocking configure", 1);
	for(i = 0; i < 4096; i++) buffer[i] = 128;
	for(i = 0; i < 16; i++) {
		rc = sc(4, dsp, (long)buffer, 4096);
		if(rc == -F_EAGAIN) break;
		if(rc != 4096) return fail("nonblocking write", rc);
	}
	if(i == 16) return fail("queue backpressure", i);
	if(io(dsp, SNDCTL_DSP_RESET, 0)) return fail("nonblocking reset", 1);
	sc(6, dsp, 0, 0);
	say("PASS OSS ioctls, mixer, exclusive queue, split frames and nonblocking writes\n");
	return 0;
}

static int play(const char *file, const char *device)
{
	int in, dsp, n, rc, offset;
	unsigned int total = 0;
	in = sc(5, (long)file, READ_ONLY, 0);
	if(in < 0) return fail("open PCM file", in);
	dsp = sc(5, (long)device, WRITE_ONLY, 0);
	if(dsp < 0) return fail("open playback", dsp);
	if(setup(dsp)) return 1;
	for(;;) {
		n = sc(3, in, (long)buffer, sizeof(buffer));
		if(n < 0) return fail("read PCM", n);
		if(!n) break;
		for(offset = 0; offset < n; offset += rc) {
			rc = sc(4, dsp, (long)buffer + offset, n - offset);
			if(rc <= 0 || rc > n - offset) return fail("write PCM", rc);
		}
		total += n;
	}
	rc = io(dsp, SNDCTL_DSP_SYNC, 0);
	if(rc) return fail("drain", rc);
	rc = set(dsp, SNDCTL_DSP_GETODELAY, -1);
	if(rc) return fail("queue after drain", rc);
	sc(6, dsp, 0, 0);
	sc(6, in, 0, 0);
	say("PASS OSS 44100 Hz S16_LE stereo input bytes ");
	number(total); say("\n");
	return total ? 0 : 1;
}

void entry(unsigned int *sp)
{
	const char **argv = (const char **)(sp + 1);
	int status;
	if(sp[0] == 2 && same(argv[1], "--check")) status = check();
	else if(sp[0] == 2 || sp[0] == 3) status = play(argv[1], sp[0] == 3 ? argv[2] : "/dev/dsp");
	else {
		say("Usage: ossplay RAW_44100_S16LE_STEREO [DSP] or ossplay --check\n");
		status = 2;
	}
	sc(1, status, 0, 0);
	for(;;) {}
}
