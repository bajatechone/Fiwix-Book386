#ifndef BOOK386_DOS_VGA_H
#define BOOK386_DOS_VGA_H

void dos_vga_reset(unsigned int mode);
int dos_vga_read(unsigned int port);
void dos_vga_write(unsigned int port, unsigned int value, volatile unsigned char *aperture);
const volatile unsigned char *dos_vga_frame(volatile unsigned char *aperture);

#endif
