#ifndef BOOK386_DOS_DISPLAY_H
#define BOOK386_DOS_DISPLAY_H

#define DOS_TEXT_COLS 80
#define DOS_TEXT_ROWS 25
#define DOS_RASTER_W 320
#define DOS_RASTER_H 200
#define DOS_TEXT_BYTES (DOS_TEXT_COLS * DOS_TEXT_ROWS * 2)
#define DOS_RASTER_BYTES (DOS_RASTER_W * DOS_RASTER_H)

enum dos_packet_type { DOS_TEXT = 1, DOS_RASTER, DOS_DATA, DOS_PALETTE, DOS_END };
#define DOS_RASTER_SCAN_KEYS 0x8000
/* A DOS-only event on the graphics input pipe, carrying a set-1 scan byte. */
#define DOS_KEY_SCAN 0x100

struct dos_packet {
    unsigned short type, offset;
    unsigned char data[60];
};

_Static_assert(sizeof(struct dos_packet) == 64, "DOS display packet size");

#endif
