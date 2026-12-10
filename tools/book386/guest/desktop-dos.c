#include <fiwix/font.h>
#include "desktop-dos.h"
#include "dos-display.h"

extern struct fbcon_font_desc font_lat9_8x16;

static const unsigned short text_palette[] = {
    0x0000, 0x0015, 0x0540, 0x0555, 0xa800, 0xa815, 0xaaa0, 0xad55,
    0x52aa, 0x52bf, 0x57ea, 0x57ff, 0xfaaa, 0xfabf, 0xffea, 0xffff,
};

static struct {
    struct {
        unsigned char data[DOS_RASTER_BYTES];
        unsigned short palette[256];
        int mode, cursor;
    } frames[2];
    struct dos_packet packet;
    int visible, changed, assembling, received, data_bytes, palette_bytes;
} surface;

void dos_surface_reset(void)
{
    surface.visible = surface.changed = surface.assembling = surface.received = 0;
    surface.frames[0].mode = 0;
}

int dos_surface_changed(void)
{
    int changed = surface.changed;
    surface.changed = 0;
    return changed;
}

int dos_surface_scan_keys(void)
{
    int front = surface.visible;
    return surface.frames[front].mode == DOS_RASTER &&
           (surface.frames[front].cursor & DOS_RASTER_SCAN_KEYS);
}

static void receive_packet(void)
{
    const struct dos_packet *cmd = &surface.packet;
    int back = !surface.visible;
    if (cmd->type == DOS_TEXT || cmd->type == DOS_RASTER) {
        surface.frames[back].mode = cmd->type;
        surface.frames[back].cursor = cmd->offset;
        surface.data_bytes = surface.palette_bytes = 0;
        surface.assembling = 1;
        return;
    }
    if (!surface.assembling)
        return;
    int raster = surface.frames[back].mode == DOS_RASTER;
    int total = raster ? DOS_RASTER_BYTES : DOS_TEXT_BYTES;
    if (cmd->type == DOS_END) {
        if (surface.data_bytes == total && (!raster || surface.palette_bytes == 512)) {
            if (raster && surface.frames[surface.visible].mode == DOS_RASTER &&
                surface.changed != DOS_REDRAW_WINDOW)
                surface.changed = DOS_REDRAW_RASTER;
            else
                surface.changed = DOS_REDRAW_WINDOW;
            surface.visible = back;
        }
        surface.assembling = 0;
    } else if (cmd->type == DOS_DATA && cmd->offset == surface.data_bytes) {
        for (unsigned int i = 0; i < sizeof(cmd->data) && surface.data_bytes < total; i++)
            surface.frames[back].data[surface.data_bytes++] = cmd->data[i];
    } else if (cmd->type == DOS_PALETTE && raster && cmd->offset == surface.palette_bytes) {
        for (unsigned int i = 0; i < sizeof(cmd->data) && surface.palette_bytes < 512; i += 2) {
            surface.frames[back].palette[surface.palette_bytes / 2] =
                cmd->data[i] | (cmd->data[i + 1] << 8);
            surface.palette_bytes += 2;
        }
    }
}

void dos_receive(const unsigned char *bytes, int count)
{
    unsigned char *packet = (unsigned char *)&surface.packet;
    for (int i = 0; i < count; i++) {
        packet[surface.received++] = bytes[i];
        if (surface.received == sizeof(surface.packet)) {
            receive_packet();
            surface.received = 0;
        }
    }
}

void dos_render_line(unsigned short *pixels, int origin, int line,
                     int left, int right, int width, int height)
{
    const unsigned char *font = font_lat9_8x16.data;
    int front = surface.visible, mode = surface.frames[front].mode;
    const unsigned char *data = surface.frames[front].data;
    for (int x = left; x < right; x++)
        pixels[x] = 0;

    if (mode == DOS_RASTER) {
        int x0 = origin + (width - DOS_RASTER_W) / 2;
        int y = line - (height - DOS_RASTER_H) / 2;
        if (y < 0 || y >= DOS_RASTER_H)
            return;
        int lo = left > x0 ? left : x0;
        int hi = right < x0 + DOS_RASTER_W ? right : x0 + DOS_RASTER_W;
        data += y * DOS_RASTER_W;
        const unsigned short *palette = surface.frames[front].palette;
        for (int x = lo; x < hi; x++)
            pixels[x] = palette[data[x - x0]];
    } else if (mode == DOS_TEXT) {
        int cw = width / DOS_TEXT_COLS, ch = height / DOS_TEXT_ROWS;
        if (cw < 1 || ch < 1)
            return;
        int y = line / ch, yy = line % ch;
        if (y >= DOS_TEXT_ROWS)
            return;
        int glyph_y = yy * 16 / ch;
        int first = (left - origin) / cw;
        for (int col = first; col < DOS_TEXT_COLS; col++) {
            int x0 = origin + col * cw;
            if (x0 >= right)
                break;
            int cell = y * DOS_TEXT_COLS + col;
            int charcode = data[cell * 2], attr = data[cell * 2 + 1];
            unsigned char bits = font[charcode * 16 + glyph_y];
            if (cell == surface.frames[front].cursor && yy == ch - 1)
                bits = 0xff;
            for (int x = x0 < left ? left : x0; x < x0 + cw && x < right; x++) {
                int ink = bits & (0x80 >> ((x - x0) * 8 / cw));
                pixels[x] = text_palette[ink ? attr & 15 : (attr >> 4) & 7];
            }
        }
    }
}
