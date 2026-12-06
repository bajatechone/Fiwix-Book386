#include "aperture.h"
#include "fbcon_v20.h"

static int linear_bank(void *context, g_u32 bank)
{
	(void)context;
	return bank != 0;
}

int fbcon_v20_glyph(unsigned char *base, unsigned int size, unsigned int pitch,
		    unsigned int offset, const unsigned char *font,
		    unsigned int height, unsigned int fg, unsigned int bg)
{
	struct p_aperture aperture = { 0, linear_bank, base, size, 1 };
	struct g_bank bank;
	unsigned char row[32];
	unsigned int y, x, color;

	if(!font || !height || height > 16 || pitch < sizeof(row) ||
	   offset >= size || offset % pitch > pitch - sizeof(row) ||
	   size - offset < sizeof(row) ||
	   height - 1 > (size - offset - sizeof(row)) / pitch) {
		return G_BAD;
	}
	if(p_aperture_bank(&aperture, size, size, 0, &bank) != G_OK) {
		return G_BAD;
	}

	for(y = 0; y < height; y++, offset += pitch) {
		for(x = 0; x < 8; x++) {
			color = font[y] & (0x80u >> x) ? fg : bg;
			row[4 * x] = color;
			row[4 * x + 1] = color >> 8;
			row[4 * x + 2] = color >> 16;
			row[4 * x + 3] = 0;
		}
		if(g_transfer(&bank, offset, row, sizeof(row), 1) != G_OK) {
			return G_FAULT;
		}
	}
	return G_OK;
}
