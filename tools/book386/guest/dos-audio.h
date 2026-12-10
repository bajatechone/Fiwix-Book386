#ifndef BOOK386_DOS_AUDIO_H
#define BOOK386_DOS_AUDIO_H

int dos_audio_read(unsigned int port);
void dos_audio_write(unsigned int port, unsigned int value);
int dos_audio_service(const volatile unsigned char *memory, unsigned int size, unsigned int now);

#endif
