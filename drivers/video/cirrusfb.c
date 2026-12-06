/*
 * GD5428 ISA banked console. GRUB selects the mode before kernel entry.
 * The console owns the A0000 window. On-card scrolling is opt-in and
 * gated by overlap and clear checks. Glyph drawing uses CPU writes.
 * After an engine timeout the caller repaints from its text buffer.
 */

#include <fiwix/asm.h>
#include <fiwix/cirrusfb.h>
#include <fiwix/console.h>
#include <fiwix/string.h>

#define VGA_CRTC_INDEX 0x3d4
#define VGA_SEQ_INDEX  0x3c4
#define VGA_GC_INDEX   0x3ce
#define CIRRUS_ID      0x27
#define CIRRUS_GD5428  0x98
#define CIRRUS_UNLOCK  0x1206
#define CIRRUS_BANK    0x09
#define CIRRUS_MODE    0x0b
#define CIRRUS_DUAL    0x01
#define CIRRUS_16K     0x20
#define BLT_STATUS     0x31
#define BLT_BUSY       0x01
#define BLT_START      0x02
#define BLT_RESET      0x04
#define BLT_COPY       0x0d
#define BLT_BACKWARDS  0x01
#define BLT_BATCH_ROWS 8

static unsigned int selected_bank;
static int scroll_enabled;
static int fill_enabled;
static unsigned int glyph_source;
static unsigned char glyph_vga_colors[2];

int cirrusfb_is_gd5428(void)
{
	unsigned char index, seq_index, seq_lock, id;

	if(!(inport_b(0x3cc) & 1)) {
		return 0;
	}
	seq_index = inport_b(VGA_SEQ_INDEX);
	outport_b(VGA_SEQ_INDEX, CIRRUS_UNLOCK & 0xff);
	seq_lock = inport_b(VGA_SEQ_INDEX + 1);
	outport_w(VGA_SEQ_INDEX, CIRRUS_UNLOCK);
	index = inport_b(VGA_CRTC_INDEX);
	outport_b(VGA_CRTC_INDEX, CIRRUS_ID);
	id = inport_b(VGA_CRTC_INDEX + 1);
	outport_b(VGA_CRTC_INDEX, index);
	outport_b(VGA_SEQ_INDEX + 1, seq_lock);
	outport_b(VGA_SEQ_INDEX, seq_index);
	return (id & 0xfc) == CIRRUS_GD5428;
}

void cirrusfb_init(void)
{
	unsigned char mode;

	outport_w(VGA_SEQ_INDEX, CIRRUS_UNLOCK);
	outport_b(VGA_GC_INDEX, CIRRUS_MODE);
	mode = inport_b(VGA_GC_INDEX + 1);
	/* One contiguous 64 KiB window, with the bank register in 16 KiB units. */
	outport_b(VGA_GC_INDEX + 1, (mode & ~CIRRUS_DUAL) | CIRRUS_16K);
	outport_w(VGA_GC_INDEX, CIRRUS_BANK);
	selected_bank = 0;
}

static void cirrusfb_transfer(unsigned int offset, const unsigned char *data,
			      unsigned int count, unsigned char *readback, unsigned int limit)
{
	unsigned int flags, in_window, chunk, bank;
	unsigned char *window;

	if((offset | count) & 1 || offset > limit || count > limit - offset) {
		return;
	}
	window = (unsigned char *)video.address;
	while(count) {
		in_window = offset & (CIRRUS_FB_WINDOW - 1);
		chunk = CIRRUS_FB_WINDOW - in_window;
		if(chunk > count) {
			chunk = count;
		}
		if(chunk > 128) {
			chunk = 128;
		}
		/* A cursor or console interrupt must not change this bank mid-copy. */
		bank = (offset >> 14) & ~3u;
		SAVE_FLAGS(flags); CLI();
		if(bank != selected_bank) {
			outport_w(VGA_GC_INDEX, (bank << 8) | CIRRUS_BANK);
			selected_bank = bank;
		}
		if(readback) {
			memcpy_b(readback, window + in_window, chunk);
			readback += chunk;
		} else if(data) {
			memcpy_w(window + in_window, data, chunk / 2);
			data += chunk;
		} else {
			memset_w(window + in_window, 0, chunk / 2);
		}
		RESTORE_FLAGS(flags);
		count -= chunk;
		offset += chunk;
	}
}

void cirrusfb_write(unsigned int offset, const unsigned char *data, unsigned int count)
{
	cirrusfb_transfer(offset, data, count, 0, video.fb_size);
}

void cirrusfb_clear(unsigned int offset, unsigned int count)
{
	cirrusfb_transfer(offset, 0, count, 0, video.fb_size);
}

static void blt_reg(unsigned int reg, unsigned int value)
{
	outport_w(VGA_GC_INDEX, ((value & 0xff) << 8) | reg);
}

static void blt_word(unsigned int reg, unsigned int value)
{
	blt_reg(reg, value);
	blt_reg(reg + 1, value >> 8);
}

static int blt_idle(void)
{
	unsigned int n;

	outport_b(VGA_GC_INDEX, BLT_STATUS);
	for(n = 0; n < 1024; n++) {
		if(!(inport_b(VGA_GC_INDEX + 1) & BLT_BUSY)) {
			return 1;
		}
	}
	return 0;
}

static int blt_rows(unsigned int dst, unsigned int src, unsigned int pitch,
		    unsigned int rows, int backwards, unsigned int src_pitch)
{
	unsigned int flags;
	int ok;

	SAVE_FLAGS(flags); CLI();
	ok = blt_idle();
	if(ok) {
		blt_word(0x20, pitch - 1);
		blt_word(0x22, rows - 1);
		blt_word(0x24, pitch);
		blt_word(0x26, src_pitch);
		blt_word(0x28, dst);
		blt_reg(0x2a, dst >> 16);
		blt_word(0x2c, src);
		blt_reg(0x2e, src >> 16);
		blt_reg(0x2f, 0);
		blt_reg(0x30, backwards ? BLT_BACKWARDS : 0);
		blt_reg(0x32, BLT_COPY);
		blt_reg(BLT_STATUS, BLT_START);
		ok = blt_idle();
	}
	if(!ok) {
		blt_reg(BLT_STATUS, BLT_RESET);
		blt_reg(BLT_STATUS, 0);
		scroll_enabled = 0;
		fill_enabled = 0;
	}
	RESTORE_FLAGS(flags);
	return ok;
}

int cirrusfb_enable_scroll(void)
{
	unsigned char pattern[192], actual[192];
	unsigned int i;
	const unsigned int base = 0xffe0;
	int ok = 0;

	if(video.fb_size < base + sizeof(pattern) || video.fb_pitch > 2048) {
		return 0;
	}
	for(i = 0; i < sizeof(pattern); i++) {
		pattern[i] = i;
	}
	/* Check overlapping VRAM copies in both directions across a bank. */
	cirrusfb_write(base, pattern, sizeof(pattern));
	if(blt_rows(base + 191, base + 127, 64, 2, 1, 64)) {
		cirrusfb_transfer(base + 64, 0, 128, actual, video.fb_size);
		if(!memcmp(actual, pattern, 128) && blt_rows(base, base + 64, 64, 2, 0, 64)) {
			cirrusfb_transfer(base, 0, 128, actual, video.fb_size);
			ok = !memcmp(actual, pattern, 128);
		}
	}
	if(ok && video.fb_pitch >= 64 && video.fb_size + video.fb_pitch + 64 <= video.memsize) {
		unsigned int end = video.fb_size + video.fb_pitch;

		/* Verify pitch zero repeats a zero row instead of reading its neighbor. */
		cirrusfb_transfer(video.fb_size, 0, video.fb_pitch, 0, video.memsize);
		cirrusfb_transfer(end, pattern + 64, 64, 0, video.memsize);
		if(blt_rows(base, end - 64, 64, 2, 0, 0)) {
			cirrusfb_transfer(base, 0, 128, actual, video.fb_size);
			memset_b(pattern, 0, 128);
			fill_enabled = !memcmp(actual, pattern, 128);
		} else {
			ok = 0;
		}
		cirrusfb_transfer(end, 0, 64, 0, video.memsize);
	}
	cirrusfb_clear(base, sizeof(pattern));
	scroll_enabled = ok;
	return ok + fill_enabled;
}

/* Return zero before doing any work when disabled, or -1 after a fault. */
int cirrusfb_copy_rows(unsigned int dst, unsigned int src, unsigned int rows)
{
	unsigned int pitch, bytes, count, step;
	int backwards;

	if(!scroll_enabled) {
		return 0;
	}
	pitch = video.fb_pitch;
	if(!pitch || pitch > 2048 || !rows || rows > (unsigned int)video.fb_size / pitch) {
		return 0;
	}
	bytes = rows * pitch;
	if(src > (unsigned int)video.fb_size - bytes || dst > (unsigned int)video.fb_size - bytes) {
		return 0;
	}
	backwards = dst > src;
	if(backwards) {
		dst += bytes - 1;
		src += bytes - 1;
	}
	while(rows) {
		count = rows > BLT_BATCH_ROWS ? BLT_BATCH_ROWS : rows;
		if(!blt_rows(dst, src, pitch, count, backwards, pitch)) {
			return -1;
		}
		step = count * pitch;
		if(backwards) {
			dst -= step;
			src -= step;
		} else {
			dst += step;
			src += step;
		}
		rows -= count;
	}
	return 1;
}

void cirrusfb_clear_scrolled(unsigned int offset, unsigned int count)
{
	unsigned int pitch = video.fb_pitch;

	/* The console requests exactly one text row (at most 16 scanlines). */
	if(fill_enabled && pitch && count && !(count % pitch) &&
	   count / pitch <= 16 && offset <= (unsigned int)video.fb_size &&
	   count <= (unsigned int)video.fb_size - offset &&
	   blt_rows(offset, video.fb_size, pitch, count / pitch, 0, 0)) {
		return;
	}
	cirrusfb_clear(offset, count);
}

/* Screen-to-screen color expansion consumes one bitmap byte per 8-pixel row. */
static int blt_glyph(unsigned int dst, unsigned int src, unsigned int rows,
		     unsigned short fg, unsigned short bg)
{
	if(!blt_idle()) {
		return 0;
	}
	blt_word(0x20, 15);
	blt_word(0x22, rows - 1);
	blt_word(0x24, video.fb_pitch);
	blt_word(0x26, 1);
	blt_word(0x28, dst);
	blt_reg(0x2a, dst >> 16);
	blt_word(0x2c, src);
	blt_reg(0x2e, src >> 16);
	blt_reg(0x2f, 0);
	blt_reg(0, bg);
	blt_reg(1, fg);
	blt_reg(0x10, bg >> 8);
	blt_reg(0x11, fg >> 8);
	blt_reg(0x30, 0x90); /* Color expansion, 16-bit output. */
	blt_reg(0x32, BLT_COPY);
	blt_reg(BLT_STATUS, BLT_START);
	return blt_idle();
}

static int write_glyph(unsigned int dst, const unsigned char *bitmap, unsigned int rows,
		       unsigned short fg, unsigned short bg)
{
	unsigned int flags;
	unsigned char packed[16] = { 0 };
	int ok;

	memcpy_b(packed, bitmap, rows);
	SAVE_FLAGS(flags); CLI();
	cirrusfb_transfer(glyph_source, packed, sizeof(packed), 0, video.memsize);
	ok = blt_glyph(dst, glyph_source, rows, fg, bg);
	if(!ok) {
		blt_reg(BLT_STATUS, BLT_RESET);
		blt_reg(BLT_STATUS, 0);
		glyph_source = 0;
		scroll_enabled = fill_enabled = 0;
	}
	/* GR0/GR1 also control CPU writes through the VGA aperture. */
	blt_reg(0, glyph_vga_colors[0]);
	blt_reg(1, glyph_vga_colors[1]);
	RESTORE_FLAGS(flags);
	return ok;
}

int cirrusfb_enable_glyphs(void)
{
	const unsigned char sample[16] = {
		0xa5, 0x3c, 0x11, 0xee, 0x80, 0x01, 0x42, 0xbd,
		0x00, 0xff, 0x7f, 0x81, 0x24, 0x5a, 0xc3, 0x09
	};
	const unsigned short fg = 0xb46e, bg = 0x29d3;
	unsigned short actual[8], ink, paper;
	unsigned int pass, x, y, offset;
	int ok = 1;

	if(video.fb_pitch < 32 || video.fb_size < 16 * video.fb_pitch ||
	   video.fb_size + video.fb_pitch + 16 > video.memsize) {
		return 0;
	}
	/* The scroll clear seed occupies the first off-screen scanline. */
	glyph_source = video.fb_size + video.fb_pitch;
	outport_b(VGA_GC_INDEX, 0);
	glyph_vga_colors[0] = inport_b(VGA_GC_INDEX + 1);
	outport_b(VGA_GC_INDEX, 1);
	glyph_vga_colors[1] = inport_b(VGA_GC_INDEX + 1);

	/* Consecutive jobs must leave CPU uploads and software drawing usable. */
	for(pass = 0; pass < 2 && ok; pass++) {
		ink = pass ? bg : fg;
		paper = pass ? fg : bg;
		ok = write_glyph(pass * 16, sample, sizeof(sample), ink, paper);
		for(y = 0; y < sizeof(sample) && ok; y++) {
			offset = y * video.fb_pitch + pass * 16;
			cirrusfb_transfer(offset, 0, sizeof(actual), (unsigned char *)actual, video.fb_size);
			for(x = 0; x < 8; x++) {
				if(actual[x] != ((sample[y] & (0x80 >> x)) ? ink : paper)) {
					ok = 0;
					break;
				}
			}
		}
	}
	for(y = 0; y < sizeof(sample); y++) {
		cirrusfb_clear(y * video.fb_pitch, 32);
	}
	if(!ok) {
		glyph_source = 0;
	}
	return ok;
}

int cirrusfb_draw_glyph(unsigned int dst, const unsigned char *bitmap,
			unsigned int rows, unsigned short fg, unsigned short bg)
{
	if(!glyph_source || !rows || rows > 16 || dst >= (unsigned int)video.fb_size ||
	   (dst % video.fb_pitch) > (unsigned int)video.fb_pitch - 16 ||
	   (rows - 1) * video.fb_pitch + 16 > (unsigned int)video.fb_size - dst) {
		return 0;
	}
	return write_glyph(dst, bitmap, rows, fg, bg);
}
