#include <fiwix/font.h>
#include "desktop-files.h"

extern struct fbcon_font_desc font_lat9_8x16;

#define SILVER 0xc618
#define WHITE 0xffff
#define SHADOW 0x7bef
#define BLACK 0x0000

static void span(unsigned short *pixels, int left, int right, unsigned short color)
{
    for (int x = left; x < right; x++)
        pixels[x] = color;
}

static void bevel(unsigned short *pixels, int x, int y, int left, int right,
                  const struct files_draw *cmd)
{
    int end = x + cmd->w;
    unsigned short light = cmd->color ? SHADOW : WHITE;
    unsigned short dark = cmd->color ? WHITE : BLACK;
    if (!y || y == cmd->h - 1) {
        span(pixels, left, right, y ? dark : light);
    } else {
        span(pixels, left, right, SILVER);
        if (left == x)
            pixels[x] = light;
        if (right == end)
            pixels[end - 1] = dark;
    }
}

static void text(unsigned short *pixels, int x, int y, int left, int right,
                 const struct files_draw *cmd)
{
    const unsigned char *font = font_lat9_8x16.data;
    for (int i = 0; i < FILES_TEXT_LIMIT && cmd->text[i] && x < right; i++, x += 8) {
        unsigned char ch = cmd->text[i];
        if (x + 8 <= left)
            continue;
        unsigned char bits = font[16 * (ch >= ' ' && ch <= '~' ? ch : '?') + y];
        for (int bit = 0; bit < 8 && x + bit < right; bit++) {
            if (x + bit >= left && bits & (0x80 >> bit))
                pixels[x + bit] = cmd->color;
        }
    }
}

static void icon(unsigned short *pixels, int x, int y, int left, int right, int which)
{
    /* Each 12x12 mask has a dark outline and a colored fill. */
    static const unsigned short shapes[ICON_COUNT][12] = {
        [ICON_FOLDER] = { 0, 0x3c0, 0x420, 0x7fe, 0x402, 0x402, 0x402, 0x402, 0x402, 0x7fe },
        [ICON_OPEN] = { 0, 0x3c0, 0x420, 0x7f8, 0x409, 0x7ff, 0x802, 0x804, 0x808, 0x7f0 },
        [ICON_DOCUMENT] = { 0x3e0, 0x220, 0x230, 0x238, 0x20c, 0x2e4, 0x204, 0x2e4, 0x204, 0x2e4, 0x204, 0x3fc },
        [ICON_LINK] = { 0x1e0, 0x210, 0x408, 0x888, 0x814, 0x420, 0x084, 0x148, 0x111, 0x102, 0x084, 0x078 },
        [ICON_PROGRAM] = { 0, 0x7fe, 0x402, 0x7fe, 0x402, 0x552, 0x4a2, 0x402, 0x402, 0x7fe },
        [ICON_UP] = { 0x080, 0x1c0, 0x3e0, 0x7f0, 0x1c0, 0x1c0, 0x1c0, 0x1c0, 0x1c0, 0, 0x7f0 },
        [ICON_CUT] = { 0x801, 0x402, 0x204, 0x108, 0x090, 0x060, 0x090, 0x108, 0x294, 0x294, 0x108 },
        [ICON_COPY] = { 0x3f0, 0x210, 0x2fc, 0x284, 0x2b4, 0x284, 0x2b4, 0x284, 0x3b4, 0x084, 0x0fc },
        [ICON_PASTE] = { 0x0f0, 0x308, 0x4f4, 0x404, 0x47c, 0x444, 0x454, 0x444, 0x454, 0x444, 0x7fc },
        [ICON_DELETE] = { 0x0e0, 0x110, 0x7fc, 0x204, 0x3f8, 0x2a8, 0x2a8, 0x2a8, 0x2a8, 0x3f8 },
        [ICON_RENAME] = { 0, 0x00e, 0x01a, 0x034, 0x068, 0x0d0, 0x1a0, 0x340, 0x680, 0x700, 0xff0 },
        [ICON_SEARCH] = { 0x1e0, 0x210, 0x408, 0x408, 0x408, 0x210, 0x1e8, 0x014, 0x00a, 0x004 },
        [ICON_INFO] = { 0x1f0, 0x208, 0x444, 0x404, 0x444, 0x444, 0x444, 0x444, 0x208, 0x1f0 },
        [ICON_SORT] = { 0x7e0, 0, 0x7e0, 0, 0x7e8, 0x008, 0x7e8, 0x01c, 0x00c, 0x008 },
        [ICON_NEW_FOLDER] = { 0x100, 0x3c0, 0x7e0, 0x7fe, 0x402, 0x402, 0x492, 0x5fa, 0x492, 0x7fe },
        [ICON_REFRESH] = { 0x03c, 0x0c4, 0x104, 0x208, 0x21c, 0x200, 0x07e, 0x010, 0x210, 0x220, 0x1c0 },
        [ICON_ARROW_UP] = { 0, 0, 0x040, 0x0e0, 0x1f0, 0x3f8, 0x7fc },
        [ICON_ARROW_DOWN] = { 0, 0, 0x7fc, 0x3f8, 0x1f0, 0x0e0, 0x040 },
    };
    static const unsigned short fills[ICON_COUNT] = {
        [ICON_FOLDER] = 0xff43, [ICON_OPEN] = 0xff43, [ICON_NEW_FOLDER] = 0xff43,
        [ICON_DOCUMENT] = WHITE, [ICON_COPY] = WHITE, [ICON_PASTE] = 0xff4b,
        [ICON_PROGRAM] = 0x867f, [ICON_SEARCH] = 0xcfdf, [ICON_DELETE] = 0xbdf7,
    };
    unsigned int bits = shapes[which][y];
    for (int at = left; at < right; at++) {
        unsigned int bit = 0x800U >> (at - x);
        if (bits & bit) {
            pixels[at] = BLACK;
        } else if (fills[which] && (bits & ~(bit - 1)) && (bits & (bit - 1))) {
            pixels[at] = fills[which];
        }
    }
}

void files_render_line(const struct files_surface *surface, unsigned short *pixels,
                       int x, int y, int left, int right)
{
    span(pixels, left, right, SILVER);
    const struct files_draw *frame = surface->frames[surface->visible];
    for (int i = 0; i < surface->count[surface->visible]; i++) {
        const struct files_draw *cmd = &frame[i];
        int line = y - cmd->y;
        int start = x + cmd->x, end = start + cmd->w;
        if (line < 0 || line >= cmd->h || end <= left || start >= right)
            continue;
        int lo = start > left ? start : left;
        int hi = end < right ? end : right;
        switch (cmd->type) {
        case FILES_RECT: span(pixels, lo, hi, cmd->color); break;
        case FILES_TEXT: text(pixels, start, line, lo, hi, cmd); break;
        case FILES_BEVEL: bevel(pixels, start, line, lo, hi, cmd); break;
        case FILES_ICON: icon(pixels, start, line, lo, hi, cmd->color); break;
        }
    }
}

static void receive_command(struct files_surface *surface)
{
    struct files_draw *cmd = &surface->pending;
    int next = !surface->visible;
    switch (cmd->type) {
    case FILES_BEGIN:
        surface->count[next] = 0;
        surface->receiving = 1;
        return;
    case FILES_END:
        if (surface->receiving) {
            surface->visible = next;
            surface->changed = 1;
            surface->receiving = 0;
        }
        return;
    case FILES_RUN_TEXT:
        if (surface->run_requested)
            return;
        for (unsigned int i = 0; i < sizeof(cmd->text) && cmd->text[i]; i++) {
            if (surface->program_length == PATH_MAX - 1) {
                surface->program_length = -1;
                break;
            }
            if (surface->program_length >= 0)
                surface->program[surface->program_length++] = cmd->text[i];
        }
        return;
    case FILES_RUN_END:
        if (!surface->run_requested && surface->program_length > 0 && surface->program[0] == '/') {
            surface->program[surface->program_length] = '\0';
            surface->run_requested = 1;
        } else if (!surface->run_requested) {
            surface->program_length = 0;
        }
        return;
    default:
        break;
    }

    if (!surface->receiving || surface->count[next] >= FILES_DRAW_LIMIT ||
        cmd->x >= 640 || cmd->y >= 480 || !cmd->w || cmd->w > 640 || !cmd->h || cmd->h > 480)
        return;
    if (cmd->type == FILES_TEXT && cmd->h != 16)
        return;
    if (cmd->type == FILES_ICON && (cmd->color >= ICON_COUNT || cmd->w != 12 || cmd->h != 12))
        return;
    if (cmd->type < FILES_RECT || cmd->type > FILES_ICON)
        return;
    surface->frames[next][surface->count[next]++] = *cmd;
}

void files_receive(struct files_surface *surface, const unsigned char *bytes, int count)
{
    unsigned char *pending = (unsigned char *)&surface->pending;
    for (int i = 0; i < count; i++) {
        pending[surface->received++] = bytes[i];
        if (surface->received == sizeof(surface->pending)) {
            receive_command(surface);
            surface->received = 0;
        }
    }
}
