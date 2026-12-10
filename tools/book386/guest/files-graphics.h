#ifndef BOOK386_FILES_GRAPHICS_H
#define BOOK386_FILES_GRAPHICS_H

/* Private pipes between File Manager and the desktop compositor. Coordinates
 * are pixels relative to the client area, never framebuffer addresses.
 */
#define FILES_DRAW_LIMIT 256
#define FILES_TEXT_LIMIT 52  /* A draw packet is 64 bytes, a divisor of PIPE_BUF. */

enum files_event_type { FILES_SIZE, FILES_KEY, FILES_CLICK };
#define FILES_ESCAPE_KEY 256

struct files_event {
    unsigned short type, x, y, value;
};

enum files_draw_type {
    FILES_BEGIN, FILES_END, FILES_RECT, FILES_TEXT, FILES_BEVEL, FILES_ICON,
    FILES_RUN_TEXT, FILES_RUN_END
};

enum files_icon {
    ICON_FOLDER, ICON_OPEN, ICON_DOCUMENT, ICON_LINK, ICON_PROGRAM,
    ICON_UP, ICON_CUT, ICON_COPY, ICON_PASTE, ICON_DELETE, ICON_RENAME,
    ICON_SEARCH, ICON_INFO, ICON_SORT, ICON_NEW_FOLDER, ICON_REFRESH,
    ICON_ARROW_UP, ICON_ARROW_DOWN, ICON_COUNT
};

struct files_draw {
    unsigned short type, x, y, w, h, color;
    char text[FILES_TEXT_LIMIT];
};

_Static_assert(sizeof(struct files_draw) == 64, "File Manager draw packet size");

#endif
