/* OSS definitions used by mpg123's static output module on Fiwix. */
#ifndef BOOK386_MPG123_SOUNDCARD_H
#define BOOK386_MPG123_SOUNDCARD_H

#include <fiwix/oss.h>

/* mpg123 probes these formats too; our driver advertises only U8 and S16_LE. */
#define AFMT_MU_LAW  0x01
#define AFMT_A_LAW   0x02
#define AFMT_S8      0x40
#define AFMT_U16_LE  0x80
#define SOUND_MASK_VOLUME 1
#define SOUND_MIXER_WRITE_VOLUME OSS_IOWR('M', 0, 4)

#endif
