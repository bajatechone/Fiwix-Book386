#ifndef _FIWIX_CIRRUSFB_H
#define _FIWIX_CIRRUSFB_H

#define CIRRUS_FB_WINDOW 0x10000u

int cirrusfb_is_gd5428(void);
void cirrusfb_init(void);
int cirrusfb_enable_scroll(void);
int cirrusfb_copy_rows(unsigned int, unsigned int, unsigned int);
void cirrusfb_write(unsigned int, const unsigned char *, unsigned int);
void cirrusfb_clear_scrolled(unsigned int, unsigned int);
void cirrusfb_clear(unsigned int, unsigned int);

int cirrusfb_enable_glyphs(void);
int cirrusfb_draw_glyph(unsigned int, const unsigned char *, unsigned int,
			unsigned short, unsigned short);

#endif
