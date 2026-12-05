/* OSS PCM playback ABI used by Book386. Distributed under the Fiwix License. */
#ifndef _FIWIX_OSS_H
#define _FIWIX_OSS_H

#define OSS_MAJOR 14
#define OSS_MIXER_MINOR 0
#define OSS_DSP_MINOR 3
#define OSS_DSP_HIGH_MINOR 19

/* Linux i386 uses 32-bit int and these ioctl direction and size fields. */
#define OSS_IO(type, nr) (((type) << 8) | (nr))
#define OSS_IOR(type, nr, size) (0x80000000U | ((size) << 16) | OSS_IO(type, nr))
#define OSS_IOWR(type, nr, size) (0xc0000000U | ((size) << 16) | OSS_IO(type, nr))

#define OSS_GETVERSION             OSS_IOR('M', 118, 4)
#define SNDCTL_DSP_RESET           OSS_IO('P', 0)
#define SNDCTL_DSP_SYNC            OSS_IO('P', 1)
#define SNDCTL_DSP_SPEED           OSS_IOWR('P', 2, 4)
#define SNDCTL_DSP_STEREO          OSS_IOWR('P', 3, 4)
#define SNDCTL_DSP_GETBLKSIZE      OSS_IOWR('P', 4, 4)
#define SNDCTL_DSP_SETFMT          OSS_IOWR('P', 5, 4)
#define SNDCTL_DSP_CHANNELS        OSS_IOWR('P', 6, 4)
#define SNDCTL_DSP_POST            OSS_IO('P', 8)
#define SNDCTL_DSP_SETFRAGMENT     OSS_IOWR('P', 10, 4)
#define SNDCTL_DSP_GETFMTS         OSS_IOR('P', 11, 4)
#define SNDCTL_DSP_GETOSPACE       OSS_IOR('P', 12, 16)
#define SNDCTL_DSP_NONBLOCK        OSS_IO('P', 14)
#define SNDCTL_DSP_GETCAPS         OSS_IOR('P', 15, 4)
#define SNDCTL_DSP_GETODELAY       OSS_IOR('P', 23, 4)
#define SOUND_PCM_READ_RATE        OSS_IOR('P', 2, 4)
#define SOUND_PCM_READ_CHANNELS    OSS_IOR('P', 6, 4)
#define SOUND_PCM_READ_BITS        OSS_IOR('P', 5, 4)

#define AFMT_QUERY                 0
#define AFMT_U8                    0x08
#define AFMT_S16_LE                0x10
#define SOUND_MASK_PCM             (1U << 4)
#define SOUND_MIXER_READ_PCM       OSS_IOR('M', 4, 4)
#define SOUND_MIXER_WRITE_PCM      OSS_IOWR('M', 4, 4)
#define SOUND_MIXER_READ_STEREODEVS OSS_IOR('M', 0xfb, 4)
#define SOUND_MIXER_READ_CAPS      OSS_IOR('M', 0xfc, 4)
#define SOUND_MIXER_READ_RECMASK   OSS_IOR('M', 0xfd, 4)
#define SOUND_MIXER_READ_DEVMASK   OSS_IOR('M', 0xfe, 4)
#define SOUND_MIXER_READ_RECSRC    OSS_IOR('M', 0xff, 4)

struct oss_buf_info {
	int fragments;
	int fragstotal;
	int fragsize;
	int bytes;
};

#endif
