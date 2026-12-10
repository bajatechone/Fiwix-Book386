#ifndef BOOK386_DESKTOP_DOS_H
#define BOOK386_DESKTOP_DOS_H

enum dos_redraw { DOS_REDRAW_NONE, DOS_REDRAW_WINDOW, DOS_REDRAW_RASTER };

void dos_surface_reset(void);
int dos_surface_changed(void);
int dos_surface_scan_keys(void);
void dos_receive(const unsigned char *bytes, int count);
void dos_render_line(unsigned short *pixels, int origin, int line,
                     int left, int right, int width, int height);

#endif
