/*
 * fiwix/drivers/video/fbcon.c
 *
 * Copyright 2021-2022, Jordi Sanfeliu. All rights reserved.
 * Portions Copyright 2024, Greg Haerr.
 * Distributed under the terms of the Fiwix License.
 */

#include <fiwix/asm.h>
#include <fiwix/cirrusfb.h>
#include <fiwix/kparms.h>
#include <fiwix/fb.h>
#include <fiwix/fbcon.h>
#include <fiwix/font.h>
#include <fiwix/console.h>
#include <fiwix/errno.h>
#include <fiwix/mm.h>
#include <fiwix/tty.h>
#include <fiwix/timer.h>
#include <fiwix/stdio.h>
#include <fiwix/string.h>

#ifdef __GNUC__
#include "book386gfx/fbcon_v20.h"
#pragma weak fbcon_v20_glyph
static int use_v20_glyphs;
#endif

#define SPACE_CHAR	32

unsigned char *font_data;
unsigned char *cursor_shape;
static unsigned char screen_is_off = 0;
static int banked_scroll_in_progress;
static struct vconsole *desktop_console;

/* RGB colors */
static int color_table[] = {
	0x000000,	/* black */
	0x0000AA,	/* blue */
	0x00AA00,	/* green */
	0x00AAAA,	/* cyan */
	0xAA0000,	/* red */
	0xAA00AA,	/* magenta */
	0xAA5000,	/* brown */
	0xAAAAAA,	/* gray */

	0x555555,	/* dark gray */
	0x5555FF,	/* light blue */
	0x55FF55,	/* light green */
	0x55FFFF,	/* light cyan */
	0xFF5555,	/* light red */
	0xFF55FF,	/* light magenta */
	0xFFFF55,	/* yellow */
	0xFFFFFF,	/* white */
};

static int get_fg_color(unsigned char color)
{
	int fg, bright;

	fg = color & 7;
	bright = (color & 0xF) & 8;
	return color_table[bright + fg];
}

static int get_bg_color(unsigned char color)
{
	int bg;

	bg = (color >> 4) & 7;
	return color_table[bg];
}

static void set_color(void *addr, int color)
{
	unsigned int *addr32;
	unsigned short int *addr16;
	unsigned char *addr8;
	short int r, g, b;

	switch(video.fb_bpp) {
		case 32:
			addr32 = (unsigned int *)addr;
			*addr32 = color;
			break;
		case 24:
			addr8 = (unsigned char *)addr;
			*(addr8++) = color & 0xFF;
			*(addr8++) = (color >> 8) & 0xFF;
			*(addr8++) = (color >> 16) & 0xFF;
			break;
		case 16:
			/* 0:5:6:5 */
			r = ((color >> 16) & 0xFF) << 8;
			g = ((color >> 8) & 0xFF) << 8;
			b = (color & 0xFF) << 8;
			addr16 = (unsigned short int *)addr;
			*addr16 = (r & 0xf800) | ((g & 0xfc00) >> 5) | ((b & 0xf800) >> 11);
			break;
		case 15:
			/* 1:5:5:5 */
			r = ((color >> 16) & 0xFF) << 8;
			g = ((color >> 8) & 0xFF) << 8;
			b = (color & 0xFF) << 8;
			addr16 = (unsigned short int *)addr;
			*addr16 = ((r & 0xf800) >> 1) | ((g & 0xf800) >> 6) | ((b & 0xf800) >> 11);
			break;
	}
}

static void clear_pixels(unsigned char *addr, unsigned int offset, unsigned int count)
{
	if(desktop_console) {
		return;
	}
	if(video.flags & VPF_BANKED_FB) {
		cirrusfb_clear(offset, count);
	} else {
		memset_b(addr + offset, 0, count);
	}
}

static void draw_banked_glyph(unsigned int offset, const unsigned char *ch, int color)
{
	unsigned short row[8], fg, bg;
	int x, y;

	set_color(&fg, get_fg_color(color));
	set_color(&bg, get_bg_color(color));
	if(ch != cursor_shape && cirrusfb_draw_glyph(offset, ch, video.fb_char_height, fg, bg)) {
		return;
	}
	for(y = 0; y < video.fb_char_height; y++, offset += video.fb_pitch) {
		if(ch == cursor_shape && !ch[y]) {
			continue;
		}
		for(x = 0; x < 8; x++) {
			row[x] = ch[y] & (0x80 >> x) ? fg : bg;
		}
		cirrusfb_write(offset, (const unsigned char *)row, sizeof(row));
	}
}

static void draw_glyph(unsigned char *addr, int x, int y, unsigned char *ch, int color)
{
	int n, b, offset;

	if(desktop_console || screen_is_off || x < 0 || y < 0 || x >= video.columns || y >= video.lines) {
		return;
	}

	offset = y * video.fb_linesize + x * video.fb_char_width * video.fb_pixelwidth;
	if(video.flags & VPF_BANKED_FB) {
		draw_banked_glyph(offset, ch, color);
		return;
	}
#ifdef __GNUC__
	if(use_v20_glyphs && ch != cursor_shape &&
	   !fbcon_v20_glyph(addr, video.fb_size, video.fb_pitch, offset, ch,
			   video.fb_char_height, get_fg_color(color), get_bg_color(color))) {
		return;
	}
#endif
	addr += offset;

	for(n = 0; n < video.fb_char_height; n++) {
		if(*(ch + n) == 0) {
			if(ch == cursor_shape) {
				addr += video.fb_pitch;
				continue;
			}
			b = video.fb_char_width - 1;
			do {
				set_color(addr, get_bg_color(color));
				addr += video.fb_pixelwidth;
				b--;
			} while(b >= 0);
		} else {
			b = video.fb_char_width - 1;
			do {
				if(*(ch + n) & (1 << b)) {
					set_color(addr, get_fg_color(color));
				} else {
					set_color(addr, get_bg_color(color));
				}
				addr += video.fb_pixelwidth;
				b--;
			} while(b >= 0);
		}
		addr += video.fb_pitch - video.fb_char_width * video.fb_pixelwidth;
	}
}

static void remove_cursor(struct vconsole *vc)
{
	int soffset;
	unsigned char *vidmem, *ch;
	short int *screen, sch;

	vidmem = vc->vidmem;
	screen = vc->screen;
	soffset = (vc->cursor_y * vc->columns) + vc->cursor_x;

	sch = screen[soffset];
	if(sch & 0xFF) {
		ch = &font_data[(sch & 0xFF) * video.fb_char_height];
	} else {
		ch = &font_data[SPACE_CHAR * video.fb_char_height];
	}
	draw_glyph(vidmem, vc->cursor_x, vc->cursor_y, ch, sch >> 8);
}

static void draw_cursor(struct vconsole *vc)
{
	unsigned char *vidmem;

	vidmem = vc->vidmem;
	draw_glyph(vidmem, vc->x, vc->y, cursor_shape, DEF_MODE >> 8);
}

void fbcon_put_char(struct vconsole *vc, unsigned char ch)
{
	short int *screen;
	unsigned char *vidmem;

	screen = vc->screen;

	if(!(vc->flags & CONSOLE_HAS_FOCUS)) {
		screen[(vc->y * vc->columns) + vc->x] = vc->color_attr | ch;
		return;
	}

	vidmem = vc->vidmem;
	draw_glyph(vidmem, vc->x, vc->y, &font_data[ch * video.fb_char_height], vc->color_attr >> 8);
	screen[(vc->y * vc->columns) + vc->x] = vc->color_attr | ch;
	vcbuf[(video.buf_y * vc->columns) + vc->x] = vc->color_attr | ch;
}

void fbcon_insert_char(struct vconsole *vc)
{
	int n, soffset;
	short int tmp, slast_ch;
	unsigned char *vidmem, *last_ch;
	short int *screen;

	vidmem = vc->vidmem;
	screen = vc->screen;
	soffset = (vc->y * vc->columns) + vc->x;
	n = vc->x;
	last_ch = &font_data[SPACE_CHAR * video.fb_char_height];
	slast_ch = BLANK_MEM;

	while(n < vc->columns) {
		tmp = screen[soffset];
		if(vc->flags & CONSOLE_HAS_FOCUS) {
			draw_glyph(vidmem, n, vc->y, last_ch, vc->color_attr >> 8);
			if(tmp & 0xFF) {
				last_ch = &font_data[(tmp & 0xFF) * video.fb_char_height];
			} else {
				last_ch = &font_data[SPACE_CHAR * video.fb_char_height];
			}
		}
		memset_w(screen + soffset, slast_ch, 1);
		slast_ch = tmp;
		soffset++;
		n++;
	}
}

void fbcon_delete_char(struct vconsole *vc)
{
	int n, soffset;
	short int sch;
	unsigned char *vidmem, *ch;
	short int *screen;

	vidmem = vc->vidmem;
	screen = vc->screen;
	soffset = (vc->y * vc->columns) + vc->x;
	n = vc->x;

	while(n < vc->columns) {
		sch = n + 1 < vc->columns ? screen[soffset + 1] : BLANK_MEM;
		if(vc->flags & CONSOLE_HAS_FOCUS) {
			if(sch & 0xFF) {
				ch = &font_data[(sch & 0xFF) * video.fb_char_height];
			} else {
				ch = &font_data[SPACE_CHAR * video.fb_char_height];
			}
			draw_glyph(vidmem, n, vc->y, ch, vc->color_attr >> 8);
		}
		memset_w(screen + soffset, sch, 1);
		soffset++;
		n++;
	}
}

void fbcon_update_curpos(struct vconsole *vc)
{
	if(!(vc->flags & CONSOLE_HAS_FOCUS)) {
		return;
	}

	/* remove old cursor */
	if(vc->x != vc->cursor_x || vc->y != vc->cursor_y) {
		remove_cursor(vc);
	}

	if(video.flags & VPF_CURSOR_ON) {
		draw_cursor(vc);
	}
	vc->cursor_x = vc->x;
	vc->cursor_y = vc->y;
}

void fbcon_show_cursor(struct vconsole *vc, int mode)
{
	switch(mode) {
		case COND:
			if(!(video.flags & VPF_CURSOR_ON)) {
				break;
			}
			/* fall through */
		case ON:
			video.flags |= VPF_CURSOR_ON;
			fbcon_update_curpos(vc);
			break;
		case OFF:
			video.flags &= ~VPF_CURSOR_ON;
			fbcon_update_curpos(vc);
			break;
	}
}

void fbcon_get_curpos(struct vconsole *vc)
{
	/* not used */
}

void fbcon_write_screen(struct vconsole *vc, int from, int count, short int color)
{
	int cell, x, y;
	unsigned char *vidmem, *ch;

	if(vc->flags & CONSOLE_HAS_FOCUS) {
		vidmem = vc->vidmem;
		ch = &font_data[SPACE_CHAR * video.fb_char_height];
		x = from % vc->columns;
		y = from / vc->columns;
		for(cell = 0; cell < count; cell++) {
			draw_glyph(vidmem, x, y, ch, color >> 8);
			if(++x == vc->columns) {
				x = 0;
				y++;
			}
		}
	}
	memset_w(vc->screen + from, color, count);
}

void fbcon_blank_screen(struct vconsole *vc)
{
	unsigned char *vidmem;

	if(desktop_console || (vc->flags & CONSOLE_BLANKED)) {
		return;
	}

	vidmem = vc->vidmem;
	if(!(int)vidmem) {
		return;
	}

	clear_pixels(vidmem, 0, video.fb_size);
	vc->flags |= CONSOLE_BLANKED;
	fbcon_show_cursor(vc, OFF);
}

static int fbcon_banked_scroll(struct vconsole *vc, int top, int mode)
{
	unsigned int row_bytes, rows, start, count, y, cell;
	int result;

	if(!(video.flags & VPF_BANKED_FB) || !(kparms.flags & KPARMS_GD5428_BLT) ||
	   !(vc->flags & CONSOLE_HAS_FOCUS) || (vc->flags & CONSOLE_BLANKED) ||
	   desktop_console || screen_is_off || video.buf_top || top >= vc->lines - 1) {
		return 0;
	}
	row_bytes = video.fb_linesize;
	rows = (vc->lines - top - 1) * video.fb_char_height;
	start = top * row_bytes;
	banked_scroll_in_progress = 1;
	if(video.flags & VPF_CURSOR_ON) {
		remove_cursor(vc);
	}
	if(mode == SCROLL_UP) {
		result = cirrusfb_copy_rows(start, start + row_bytes, rows);
	} else {
		result = cirrusfb_copy_rows(start + row_bytes, start, rows);
	}
	if(!result) {
		banked_scroll_in_progress = 0;
		return 0;
	}

	count = vc->columns * (vc->lines - top - 1);
	cell = top * vc->columns;
	if(mode == SCROLL_UP) {
		memcpy_w(vc->screen + cell, vc->screen + cell + vc->columns, count);
		cell += count;
		start += rows * video.fb_pitch;
		if(vc->cursor_y) {
			vc->cursor_y--;
		}
	} else {
		for(y = vc->lines - 1; y > (unsigned int)top; y--) {
			memcpy_w(vc->screen + y * vc->columns,
				 vc->screen + (y - 1) * vc->columns, vc->columns);
		}
	}
	memset_w(vc->screen + cell, BLANK_MEM, vc->columns);
	if(result > 0) {
		cirrusfb_clear_scrolled(start, row_bytes);
	} else {
		/* The copy may be partial. Repaint from the updated text buffer. */
		fbcon_restore_screen(vc);
	}
	banked_scroll_in_progress = 0;
	return 1;
}

void fbcon_scroll_screen(struct vconsole *vc, int top, int mode)
{
	int soffset, poffset, count;
	int x, y;
	short int *screen, sch, pch;
	unsigned char *vidmem, *ch;

	vidmem = vc->vidmem;
	screen = vc->screen;

	if(!top) {
		top = vc->top;
	}
	if(top < 0 || top >= vc->lines || (mode != SCROLL_UP && mode != SCROLL_DOWN)) {
		return;
	}
	if(fbcon_banked_scroll(vc, top, mode)) {
		return;
	}
	switch(mode) {
		case SCROLL_UP:
			if(vc->flags & CONSOLE_HAS_FOCUS) {
				for(y = top + 1; y < vc->lines; y++) {
					for(x = 0; x < vc->columns; x++) {
						soffset = (y * vc->columns) + x;
						poffset = ((y - 1) * vc->columns) + x;
						sch = screen[soffset];
						pch = screen[poffset];
						if(sch == pch) {
							continue;
						}
						if(sch & 0xFF) {
							ch = &font_data[(sch & 0xFF) * video.fb_char_height];
						} else {
							ch = &font_data[SPACE_CHAR * video.fb_char_height];
						}
						draw_glyph(vidmem, x, y - 1, ch, sch >> 8);
					}
				}
				if(!screen_is_off) {
					count = video.fb_pitch * video.fb_char_height;
					clear_pixels(vidmem, (vc->lines - 1) * count, count);
				}
			}
			count = vc->columns * (vc->lines - top - 1);
			soffset = top * vc->columns;
			top = (top + 1) * vc->columns;
			if(vc->cursor_y) {
				vc->cursor_y--;
			}
			memcpy_w(screen + soffset, screen + top, count);
			memset_w(screen + soffset + count, BLANK_MEM, vc->columns);
			break;
		case SCROLL_DOWN:
			for(y = vc->lines - 2; y >= top; y--) {
				for(x = 0; x < vc->columns; x++) {
					if(vc->flags & CONSOLE_HAS_FOCUS) {
						soffset = (y * vc->columns) + x;
						poffset = ((y + 1) * vc->columns) + x;
						sch = screen[soffset];
						pch = screen[poffset];
						if(sch == pch) {
							continue;
						}
						if(sch & 0xFF) {
							ch = &font_data[(sch & 0xFF) * video.fb_char_height];
						} else {
							ch = &font_data[SPACE_CHAR * video.fb_char_height];
						}
						draw_glyph(vidmem, x, y + 1, ch, sch >> 8);
					}
				}
				memcpy_w(screen + (vc->columns * (y + 1)), screen + (vc->columns * y), vc->columns);
			}
			if((vc->flags & CONSOLE_HAS_FOCUS) && !screen_is_off) {
				count = video.fb_pitch * video.fb_char_height;
				clear_pixels(vidmem, top * count, count);
			}
			memset_w(screen + (top * vc->columns), BLANK_MEM, vc->columns);
			break;
	}
	return;
}

void fbcon_restore_screen(struct vconsole *vc)
{
	int x, y;
	short int *screen, sch;
	unsigned char *vidmem, *ch, c;

	vidmem = vc->vidmem;
	screen = vc->screen;

	if(!screen_is_off && !video.buf_top) {
		clear_pixels(vidmem, 0, video.fb_size);
	}
	for(y = 0; y < video.lines; y++) {
		for(x = 0; x < vc->columns; x++) {
			sch = screen[(y * vc->columns) + x];
			c = sch & 0xFF;
			if(!c || (c == SPACE_CHAR && !(sch >> 8))) {
				continue;
			}
			ch = &font_data[c * video.fb_char_height];
			draw_glyph(vidmem, x, y, ch, sch >> 8);
		}
	}
	vc->flags &= ~CONSOLE_BLANKED;
}

void fbcon_screen_on(struct vconsole *vc)
{
	unsigned int flags;
	struct callout_req creq;

	if(desktop_console) {
		return;
	}
	if(screen_is_off) {
		screen_is_off = 0;
		SAVE_FLAGS(flags); CLI();
		fbcon_restore_screen(vc);
		fbcon_update_curpos(vc);
		RESTORE_FLAGS(flags);
		vc->flags &= ~CONSOLE_BLANKED;
	}

	if(BLANK_INTERVAL) {
		creq.fn = fbcon_screen_off;
		creq.arg = (unsigned int)vc;
		add_callout(&creq, BLANK_INTERVAL);
	}
}

void fbcon_screen_off(unsigned int arg)
{
	struct vconsole *vc;
	unsigned int flags;

	vc = (struct vconsole *)arg;
	if(desktop_console) {
		return;
	}
	screen_is_off = 1;
	SAVE_FLAGS(flags); CLI();
	fbcon_blank_screen(vc);
	RESTORE_FLAGS(flags);
}

void fbcon_buf_scroll(struct vconsole *vc, int mode)
{
	short int sch;
	int y, x, offset;
	unsigned char *vidmem, *ch;

	if(desktop_console || video.buf_y <= SCREEN_LINES) {
		return;
	}

	vidmem = vc->vidmem;

	if(mode == SCROLL_UP) {
		if(video.buf_top < 0) {
			return;
		}
		if(!video.buf_top) {
			video.buf_top = (video.buf_y - SCREEN_LINES + 1) * SCREEN_COLS;
		}
		video.buf_top -= (SCREEN_LINES / 2) * SCREEN_COLS;
		if(video.buf_top < 0) {
			video.buf_top = 0;
		}
		for(offset = 0, y = 0; y < video.lines; y++) {
			for(x = 0; x < vc->columns; x++, offset++) {
				sch = vcbuf[video.buf_top + offset];
				if(sch & 0xFF) {
					ch = &font_data[(sch & 0xFF) * video.fb_char_height];
				} else {
					ch = &font_data[SPACE_CHAR * video.fb_char_height];
				}
				draw_glyph(vidmem, x, y, ch, sch >> 8);
			}
		}
		if(!video.buf_top) {
			video.buf_top = -1;
		}
		fbcon_show_cursor(vc, OFF);
		return;
	}
	if(mode == SCROLL_DOWN) {
		if(!video.buf_top) {
			return;
		}
		if(video.buf_top == video.buf_y * SCREEN_COLS) {
			return;
		}
		if(video.buf_top < 0) {
			video.buf_top = 0;
		}
		video.buf_top += (SCREEN_LINES / 2) * SCREEN_COLS;
		if(video.buf_top >= (video.buf_y - SCREEN_LINES + 1) * SCREEN_COLS) {
			video.buf_top = (video.buf_y - SCREEN_LINES + 1) * SCREEN_COLS;
		}
		for(offset = 0, y = 0; y < video.lines; y++) {
			for(x = 0; x < vc->columns; x++, offset++) {
				sch = vcbuf[video.buf_top + offset];
				if(sch & 0xFF) {
					ch = &font_data[(sch & 0xFF) * video.fb_char_height];
				} else {
					ch = &font_data[SPACE_CHAR * video.fb_char_height];
				}
				draw_glyph(vidmem, x, y, ch, sch >> 8);
			}
		}
		if(video.buf_top >= (video.buf_y - SCREEN_LINES + 1) * SCREEN_COLS) {
			fbcon_show_cursor(vc, ON);
			fbcon_update_curpos(vc);
		}
		return;
	}
}

void fbcon_cursor_blink(unsigned int arg)
{
	struct vconsole *vc;
	struct callout_req creq;
	static int blink_on = 0;

	vc = (struct vconsole *)arg;
	if(!(vc->flags & CONSOLE_HAS_FOCUS)) {
		return;
	}

	if(video.flags & VPF_CURSOR_ON && !screen_is_off && !banked_scroll_in_progress) {
		if(blink_on) {
			draw_cursor(vc);
		} else {
			remove_cursor(vc);
		}
	}
	blink_on = !blink_on;
	creq.fn = fbcon_cursor_blink;
	creq.arg = arg;
	add_callout(&creq, 25);		/* 250ms */
}

int fbcon_begin_desktop(void)
{
	unsigned int flags;

	SAVE_FLAGS(flags); CLI();
	if(desktop_console) {
		RESTORE_FLAGS(flags);
		return -EBUSY;
	}
	desktop_console = get_tty(MKDEV(VCONSOLES_MAJOR, current_cons))->driver_data;
	RESTORE_FLAGS(flags);
	return 0;
}

void fbcon_end_desktop(void)
{
	struct vconsole *vc;
	unsigned int flags;

	SAVE_FLAGS(flags); CLI();
	vc = desktop_console;
	desktop_console = NULL;
	screen_is_off = 0;
	video.buf_top = 0;
	fbcon_restore_screen(vc);
	fbcon_show_cursor(vc, ON);
	RESTORE_FLAGS(flags);
	fbcon_screen_on(vc);
}

int fbcon_desktop_active(void)
{
	return desktop_console != NULL;
}

void fbcon_init(void)
{
	struct fbcon_font_desc *font_desc;
	int scroll;

	/* The banked VGA aperture is already in the high kernel direct map.
	 * Keep its low linear address available to user-mode DOS memory. */
	if(!(video.flags & VPF_BANKED_FB)) {
		map_kaddr(kpage_dir, (unsigned int)video.address,
			  (unsigned int)video.address + video.memsize, 0, PAGE_PRESENT | PAGE_RW);
	}
	if(video.flags & VPF_BANKED_FB) {
		cirrusfb_init();
		if(kparms.flags & KPARMS_GD5428_BLT) {
			scroll = cirrusfb_enable_scroll();
			if(scroll) {
				printk("fbcon: GD5428 VRAM scroll copy passed self-test.\n");
				if(scroll == 2) {
					printk("fbcon: GD5428 VRAM clear passed self-test.\n");
				}
			} else {
				printk("fbcon: GD5428 scroll copy self-test failed. Using software.\n");
			}
		}
	}

	if((video.flags & VPF_BANKED_FB) && (kparms.flags & KPARMS_GD5428_GLYPHS)) {
		printk("fbcon: GD5428 glyph expansion self-test %s.\n",
			cirrusfb_enable_glyphs() ? "passed" : "failed; using software");
	}

	/* some parameters already set in multiboot.c */

	video.put_char = fbcon_put_char;
	video.insert_char = fbcon_insert_char;
	video.delete_char = fbcon_delete_char;
	video.update_curpos = fbcon_update_curpos;
	video.show_cursor = fbcon_show_cursor;
	video.get_curpos = fbcon_get_curpos;
	video.write_screen = fbcon_write_screen;
	video.blank_screen = fbcon_blank_screen;
	video.scroll_screen = fbcon_scroll_screen;
	video.restore_screen = fbcon_restore_screen;
	video.screen_on = fbcon_screen_on;
	video.buf_scroll = fbcon_buf_scroll;
	video.cursor_blink = fbcon_cursor_blink;

	if(!(font_desc = fbcon_find_font(video.fb_char_height))) {
		font_desc = fbcon_find_font(16);
	}
	font_data = font_desc->data;
	cursor_shape = font_desc->cursorshape;
#ifdef __GNUC__
	/* Use the existing BGA mapping and format, never a synthetic bank profile. */
	use_v20_glyphs = fbcon_v20_glyph && !strcmp((char *)video.signature, "BGA") &&
			video.fb_bpp == 32 && video.fb_char_width == 8 &&
			video.fb_char_height == font_desc->height && video.address &&
			video.memsize >= video.fb_size && video.fb_size > 0;
	if(use_v20_glyphs) {
		printk("fbcon: Book386 V20 software glyphs enabled.\n");
	}
#endif
}
