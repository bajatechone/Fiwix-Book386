#ifndef BOOK386_FBCON_V20_H
#define BOOK386_FBCON_V20_H

/* Packed BGRX32, eight pixels per font row, in an existing linear mapping. */
int fbcon_v20_glyph(unsigned char *base, unsigned int size, unsigned int pitch,
		    unsigned int offset, const unsigned char *font,
		    unsigned int height, unsigned int fg, unsigned int bg);

#endif
