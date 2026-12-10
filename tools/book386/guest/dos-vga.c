/* VGA sequencer, CRTC and unchained aperture for the DOS monitor. */
#include "dos-display.h"
#include "dos-vga.h"

#define PLANE_BYTES 65536

static unsigned int mode, sequencer_index, graphics_index, crtc_index, selected;
static unsigned char sequencer[256], graphics[256], crtc[256];
static unsigned char planes[4][PLANE_BYTES], raster[DOS_RASTER_BYTES];

static void copy_plane(volatile unsigned char *destination,
		       const volatile unsigned char *source)
{
	unsigned int words = PLANE_BYTES / 4;
	__asm__ volatile("rep movsl" : "+D"(destination), "+S"(source), "+c"(words) : : "memory");
}

static int unchained(void)
{
	return mode == 0x13 && !(sequencer[4] & 8);
}

void dos_vga_reset(unsigned int value)
{
	mode = value;
	sequencer[2] = 15;
	sequencer[4] = 0x0e;
	graphics[4] = 0;
	graphics[5] = 0x40;
	graphics[6] = 5;
	crtc[0x0c] = crtc[0x0d] = 0;
	crtc[0x13] = 40;
	crtc[0x14] = 0x40;
	crtc[0x17] = 0xa3;
	selected = 0;
}

int dos_vga_read(unsigned int port)
{
	switch(port) {
	case 0x3c5: return sequencer[sequencer_index];
	case 0x3cf: return graphics[graphics_index];
	case 0x3d5: return crtc[crtc_index];
	default: return -1;
	}
}

static void save_plane(const volatile unsigned char *aperture)
{
	unsigned int mask = sequencer[2] & 15;
	if(!mask) return;
	unsigned char *source = planes[selected];
	if(mask == (1U << selected)) {
		copy_plane(source, aperture);
		return;
	}
	typedef unsigned int plane_word __attribute__((may_alias, aligned(1)));
	const volatile plane_word *current = (const volatile plane_word *)aperture;
	const plane_word *saved = (const plane_word *)source;
	for(unsigned int index = 0; index < PLANE_BYTES / 4; index++) {
		unsigned int value = current[index], difference = value ^ saved[index];
		for(unsigned int byte = 0; difference; byte++, difference >>= 8, value >>= 8) {
			if(!(difference & 255)) continue;
			for(unsigned int plane = 0; plane < 4; plane++) {
				if(mask & (1U << plane)) planes[plane][index * 4 + byte] = value;
			}
		}
	}
}

static void load_plane(volatile unsigned char *aperture, unsigned int plane)
{
	if(selected == plane) return;
	selected = plane;
	copy_plane(aperture, planes[selected]);
}

void dos_vga_write(unsigned int port, unsigned int value, volatile unsigned char *aperture)
{
	switch(port) {
	case 0x3c4: sequencer_index = value; break;
	case 0x3c5:
		if(sequencer_index == 4 && (sequencer[4] & 8) && !(value & 8)) {
			for(unsigned int i = 0; i < PLANE_BYTES / 4; i++) {
				for(unsigned int plane = 0; plane < 4; plane++)
					planes[plane][i] = aperture[i * 4 + plane];
			}
			for(unsigned int i = PLANE_BYTES / 4; i < PLANE_BYTES; i++) {
				for(unsigned int plane = 0; plane < 4; plane++) planes[plane][i] = 0;
			}
			copy_plane(aperture, planes[0]);
			selected = 0;
		} else if(sequencer_index == 2 && unchained() && sequencer[2] != value) {
			save_plane(aperture);
			unsigned int mask = value & 15;
			for(unsigned int plane = 0; plane < 4; plane++) {
				if(mask & (1U << plane)) {
					load_plane(aperture, plane);
					break;
				}
			}
		}
		sequencer[sequencer_index] = value;
		break;
	case 0x3ce: graphics_index = value; break;
	case 0x3cf:
		if(graphics_index == 4 && unchained()) {
			save_plane(aperture);
			load_plane(aperture, value & 3);
		}
		graphics[graphics_index] = value;
		break;
	case 0x3d4: crtc_index = value; break;
	case 0x3d5: crtc[crtc_index] = value; break;
	}
}

const volatile unsigned char *dos_vga_frame(volatile unsigned char *aperture)
{
	if(!unchained()) return aperture;
	save_plane(aperture);
	unsigned short start = ((unsigned int)crtc[0x0c] << 8) | crtc[0x0d];
	unsigned int stride = crtc[0x13] ? crtc[0x13] * 2 : DOS_RASTER_W / 4;
	for(unsigned int y = 0; y < DOS_RASTER_H; y++) {
		for(unsigned int group = 0; group < DOS_RASTER_W / 4; group++) {
			unsigned short offset = start + y * stride + group;
			unsigned int out = y * DOS_RASTER_W + group * 4;
			raster[out] = planes[0][offset];
			raster[out + 1] = planes[1][offset];
			raster[out + 2] = planes[2][offset];
			raster[out + 3] = planes[3][offset];
		}
	}
	return raster;
}
