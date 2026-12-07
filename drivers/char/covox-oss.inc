/* OSS playback and PCM mixer for the Book386 DAC. Distributed under the Fiwix License. */
#include <fiwix/oss.h>
#include <fiwix/pcm-sample.h>
#include "covox-oss-pcm.inc"

#define OSS_RATE_MIN 8000U
#define OSS_RATE_MAX 48000U
#define OSS_RTC_RATE 8192U
#define OSS_PIT_RATE 22050U
#define OSS_MIN_FRAGMENT 8U
#define OSS_MAX_FRAGMENT 12U
#define OSS_WRITE_BYTES (4U * COVOX_CHUNK)
#define OSS_PRIME_IDLE (HZ / 4U)

static struct oss_pcm oss;
static unsigned int oss_volume = 100, oss_gain = 256;
static unsigned int oss_prime_tick;

/* Keep the buffer primed by bulk writes. POST, drain, or a short quiet
 * interval starts clips that cannot fill the watermark. This runs only
 * on logical scheduler ticks, outside the sample IRQ path. */
static int oss_start(void)
{
	int ret = 0;
	if(!pcm.running && covox_used(&pcm)) ret = start_pcm();
	if(!ret) oss_prime_tick = 0;
	return ret;
}

static void oss_prime(void)
{
	unsigned int flags;
	if(!oss_prime_tick) return;
	SAVE_FLAGS(flags); CLI();
	if(oss_prime_tick && !writer_busy && (int)(CURRENT_TICKS - oss_prime_tick) >= 0) {
		if(oss_start()) {
			oss_prime_tick = 0;
			stream_fault = COVOX_FAULT_CLOCK;
			stop_pcm();
		}
	}
	RESTORE_FLAGS(flags);
}

static void oss_clock(struct inode *i)
{
	pit_mode = MINOR(i->rdev) == OSS_DSP_HIGH_MINOR && oss.in_rate >= OSS_PIT_RATE;
	rate = pit_mode ? OSS_PIT_RATE : OSS_RTC_RATE;
	/* Use the already validated C7P restricted ATA windows. */
	covox_pio_opt_in = pit_mode ? COVOX_PIO_COMPACT : 2;
}

static int oss_open(struct inode *i, struct fd *f)
{
	unsigned int flags;
	int ret;
	if(MINOR(i->rdev) == OSS_MIXER_MINOR) return 0;
	if((f->flags & O_ACCMODE) == O_RDONLY) return -EINVAL;
	ret = covox_acquire(f);
	if(ret) return ret;
	SAVE_FLAGS(flags); CLI();
	oss = (struct oss_pcm){ .in_rate = OSS_RTC_RATE, .bits = 8, .channels = 1,
				.fragment = OSS_MAX_FRAGMENT };
	oss_prime_tick = 0;
	oss_clock(i);
	RESTORE_FLAGS(flags);
	return 0;
}

/* Caller holds the same IRQ exclusion used by the native PCM driver. */
static int oss_drain(struct fd *f)
{
	int ret;
	if(writer_busy || pcm.eof) return -EBUSY;
	if(stream_fault) return -EIO;
	if(oss.partial) return -EINVAL;
	if((ret = oss_start())) return ret;
	if(pcm.running) {
		pcm.eof = 1;
		ret = wait_pcm(f, 1);
		pcm.eof = 0;
		if(ret) return ret;
		stop_pcm();
	}
	oss.filled = oss.sum = 0;
	return 0;
}

static int oss_close(struct inode *i, struct fd *f)
{
	unsigned int flags;
	if(MINOR(i->rdev) == OSS_MIXER_MINOR) return 0;
	SAVE_FLAGS(flags); CLI();
	if(owner == f && !(f->flags & O_NONBLOCK)) {
		/* Complete PCM frames are still drainable with a short final write. */
		oss.partial = 0;
		(void)oss_drain(f);
	}
	oss_prime_tick = 0;
	RESTORE_FLAGS(flags);
	return covox_close(i, f);
}

static int oss_write(struct inode *i, struct fd *f, const char *buffer, __size_t count)
{
	unsigned int flags, needed, head, gain, out_rate;
	struct oss_pcm next;
	int ret;

	if(MINOR(i->rdev) == OSS_MIXER_MINOR) return -EINVAL;
	if(!count) return 0;
	SAVE_FLAGS(flags); CLI();
	for(;;) {
		if(owner != f || stream_fault || pcm.eof) {
			ret = owner != f ? -EBADF : stream_fault ? -EIO : -EBUSY;
			goto out;
		}
		if(count > OSS_WRITE_BYTES) count = OSS_WRITE_BYTES;
		needed = oss_output_count(&oss, count, rate);
		if(needed > COVOX_CHUNK) {
			count = (COVOX_CHUNK * oss.in_rate - oss.filled) / rate;
			count = count * oss_frame_size(&oss) - oss.partial;
			needed = oss_output_count(&oss, count, rate);
		}
		if(!writer_busy && needed <= COVOX_CAPACITY - covox_used(&pcm)) break;
		if(f->flags & O_NONBLOCK) {
			ret = -EAGAIN;
			goto out;
		}
		if(writer_busy) {
			wait_space++;
			ret = sleep(&space_event, PROC_INTERRUPTIBLE);
			wait_space--;
			if(ret) ret = -EINTR;
		} else {
			ret = wait_pcm(f, 0);
		}
		if(ret) goto out;
	}

	writer_busy = 1;
	head = pcm.head;
	next = oss;
	gain = oss_gain;
	out_rate = rate;
	RESTORE_FLAGS(flags);

	/* The sample IRQ can still consume the published part of the ring. */
	if(next.in_rate == out_rate && next.bits == 8 && next.channels == 1 && gain == 256) {
		covox_copy(&pcm, head, (const unsigned char *)buffer, count);
	} else {
		(void)oss_convert(&next, (const unsigned char *)buffer, count,
				  out_rate, gain, pcm.ring, head);
	}

	SAVE_FLAGS(flags); CLI();
	ret = -EIO;
	if(!stream_fault) {
		covox_publish(&pcm, needed);
		ret = 0;
		if(needed && !pcm.running) {
			if(covox_used(&pcm) >= COVOX_WATERMARK) ret = oss_start();
			else oss_prime_tick = (CURRENT_TICKS + OSS_PRIME_IDLE) | 1U;
		}
		if(ret) pcm.head = head;
		else oss = next;
	}
	writer_busy = 0;
	if(wait_space) wakeup(&space_event);
	if(!ret) ret = count;
out:
	RESTORE_FLAGS(flags);
	return ret;
}

static unsigned int oss_space(unsigned int free)
{
	/* Largest app write whose complete frames fit in the output ring. */
	unsigned int frames = ((free + 1) * oss.in_rate - 1 - oss.filled) / rate;
	return (frames + 1) * oss_frame_size(&oss) - oss.partial - 1;
}

static int oss_select(struct inode *i, struct fd *f, int type)
{
	unsigned int flags;
	int ready;
	if(MINOR(i->rdev) == OSS_MIXER_MINOR) return 0;
	if(type != SEL_W) return 0;
	SAVE_FLAGS(flags); CLI();
	ready = owner == f && (stream_fault || (!writer_busy && !pcm.eof &&
		oss_space(COVOX_CAPACITY - covox_used(&pcm)) >= (1U << oss.fragment)));
	RESTORE_FLAGS(flags);
	return ready;
}

static int oss_mixer_ioctl(struct fd *f, int cmd, int *arg)
{
	unsigned int flags, left, right, vol;
	int ret, value = 0;
	switch(cmd) {
		case OSS_GETVERSION: value = 0x030802; break;
		case SOUND_MIXER_READ_DEVMASK: value = SOUND_MASK_PCM; break;
		case SOUND_MIXER_READ_PCM: break;
		case SOUND_MIXER_WRITE_PCM:
			if((f->flags & O_ACCMODE) == O_RDONLY) return -EBADF;
			if((ret = check_user_area(VERIFY_READ, arg, sizeof(*arg)))) return ret;
			break;
		case SOUND_MIXER_READ_STEREODEVS:
		case SOUND_MIXER_READ_RECMASK:
		case SOUND_MIXER_READ_RECSRC:
		case SOUND_MIXER_READ_CAPS: break;
		default: return -ENOTTY;
	}
	if((ret = check_user_area(VERIFY_WRITE, arg, sizeof(*arg)))) return ret;
	if(cmd == SOUND_MIXER_WRITE_PCM) {
		vol = *arg;
		left = vol & 0xff;
		right = (vol >> 8) & 0xff;
		if(left > 100 || right > 100) return -EINVAL;
		vol = (left + right + 1) >> 1;
		SAVE_FLAGS(flags); CLI();
		oss_volume = vol;
		oss_gain = (vol * 256 + 50) / 100;
		RESTORE_FLAGS(flags);
	}
	if(cmd == SOUND_MIXER_WRITE_PCM || cmd == SOUND_MIXER_READ_PCM) {
		vol = oss_volume;
		value = vol | (vol << 8);
	}
	*arg = value;
	return 0;
}

static int oss_ioctl(struct inode *i, struct fd *f, int cmd, unsigned int arg)
{
	unsigned int flags, size = sizeof(int), input = 0;
	int ret = 0, value = 0, *user = (int *)arg;
	struct oss_buf_info space;
	if(MINOR(i->rdev) == OSS_MIXER_MINOR) return oss_mixer_ioctl(f, cmd, user);

	switch(cmd) {
		case SNDCTL_DSP_NONBLOCK:
		case SNDCTL_DSP_RESET:
		case SNDCTL_DSP_SYNC:
		case SNDCTL_DSP_POST: size = 0; break;
		case SNDCTL_DSP_SPEED:
		case SNDCTL_DSP_CHANNELS:
		case SNDCTL_DSP_STEREO:
		case SNDCTL_DSP_SETFMT:
		case SNDCTL_DSP_SETFRAGMENT: input = 1; break;
		case SNDCTL_DSP_GETOSPACE: size = sizeof(space); break;
		case OSS_GETVERSION:
		case SNDCTL_DSP_GETFMTS:
		case SNDCTL_DSP_GETBLKSIZE:
		case SNDCTL_DSP_GETCAPS:
		case SNDCTL_DSP_GETODELAY:
		case SOUND_PCM_READ_RATE:
		case SOUND_PCM_READ_BITS:
		case SOUND_PCM_READ_CHANNELS: break;
		default: return -ENOTTY;
	}
	if(size && (ret = check_user_area(VERIFY_WRITE, user, size))) return ret;
	if(input) {
		if((ret = check_user_area(VERIFY_READ, user, size))) return ret;
		value = *user;
	}
	SAVE_FLAGS(flags); CLI();
	if(owner != f) {
		ret = -EBADF;
		goto out;
	}
	if(input && !(cmd == SNDCTL_DSP_SETFMT && value == AFMT_QUERY) &&
	   (writer_busy || pcm.running || covox_used(&pcm) || oss.partial || oss.filled)) {
		ret = -EBUSY;
		goto out;
	}
	switch(cmd) {
		case SNDCTL_DSP_RESET:
			if(writer_busy) { ret = -EBUSY; break; }
			stop_pcm();
			covox_clear(&pcm);
			stream_fault = oss.partial = oss.filled = oss.sum = oss_prime_tick = 0;
			break;
		case SNDCTL_DSP_SYNC: ret = oss_drain(f); break;
		case SNDCTL_DSP_POST:
			if(stream_fault) ret = -EIO;
			else if(writer_busy || pcm.eof) ret = -EBUSY;
			else ret = oss_start();
			break;
		case SNDCTL_DSP_NONBLOCK: f->flags |= O_NONBLOCK; break;
		case SNDCTL_DSP_SPEED:
			if(value < (int)OSS_RATE_MIN || value > (int)OSS_RATE_MAX) { ret = -EINVAL; break; }
			oss.in_rate = value;
			oss_clock(i);
			break;
		case SNDCTL_DSP_SETFMT:
			if(value == AFMT_QUERY) value = oss.bits == 16 ? AFMT_S16_LE : AFMT_U8;
			else if(value == AFMT_U8 || value == AFMT_S16_LE) oss.bits = value == AFMT_S16_LE ? 16 : 8;
			else ret = -EINVAL;
			break;
		case SNDCTL_DSP_CHANNELS:
			if(value != 1 && value != 2) { ret = -EINVAL; break; }
			oss.channels = value;
			break;
		case SNDCTL_DSP_STEREO:
			if(value != 0 && value != 1) { ret = -EINVAL; break; }
			oss.channels = value + 1;
			break;
		case SNDCTL_DSP_SETFRAGMENT:
			oss.fragment = (unsigned int)value & 0xffff;
			if(oss.fragment < OSS_MIN_FRAGMENT) oss.fragment = OSS_MIN_FRAGMENT;
			if(oss.fragment > OSS_MAX_FRAGMENT) oss.fragment = OSS_MAX_FRAGMENT;
			value = ((oss_space(COVOX_CAPACITY) >> oss.fragment) << 16) | oss.fragment;
			break;
		case SNDCTL_DSP_GETOSPACE:
			space.fragsize = 1U << oss.fragment;
			space.bytes = oss_space(COVOX_CAPACITY - covox_used(&pcm));
			space.fragments = space.bytes >> oss.fragment;
			space.fragstotal = oss_space(COVOX_CAPACITY) >> oss.fragment;
			break;
		case SNDCTL_DSP_GETODELAY:
			value = (covox_used(&pcm) * oss.in_rate + oss.filled) / rate;
			value = value * oss_frame_size(&oss) + oss.partial;
			break;
		case SNDCTL_DSP_GETBLKSIZE: value = 1U << oss.fragment; break;
		case SNDCTL_DSP_GETCAPS: value = 0; break;
		case SNDCTL_DSP_GETFMTS: value = AFMT_U8 | AFMT_S16_LE; break;
		case SOUND_PCM_READ_RATE: value = oss.in_rate; break;
		case SOUND_PCM_READ_BITS: value = oss.bits; break;
		case SOUND_PCM_READ_CHANNELS: value = oss.channels; break;
		case OSS_GETVERSION: value = 0x030802; break;
	}
out:
	RESTORE_FLAGS(flags);
	if(!ret && size) {
		if(cmd == SNDCTL_DSP_GETOSPACE) *(struct oss_buf_info *)user = space;
		else *user = value;
	}
	return ret;
}

static struct fs_operations oss_ops = {
	.open = oss_open, .close = oss_close, .write = oss_write, .ioctl = oss_ioctl,
	.select = oss_select
};
static struct device oss_device = {
	.name = "oss", .major = OSS_MAJOR,
	.minors = { (1U << OSS_MIXER_MINOR) | (1U << OSS_DSP_MINOR) |
		    (1U << OSS_DSP_HIGH_MINOR) },
	.ops = &oss_ops
};
