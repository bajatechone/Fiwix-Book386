#ifndef _FIWIX_OPL3_H
#define _FIWIX_OPL3_H
/* Local experimental character-device ABI (not OSS). */
#define OPL3_MAJOR 240
#define OPL3_MINOR 0
#define OPL3_BASE 0x388
#define OPL3_BATCH 64
/* Each write: register low, bank (0/1), value, repeated. */
#define OPL3_RESET 0x4f01
void opl3_init(void);
#endif
