#ifndef BOOK386_DESKTOP_FILES_H
#define BOOK386_DESKTOP_FILES_H

#include <fiwix/limits.h>
#include "files-graphics.h"

struct files_surface {
    struct files_draw frames[2][FILES_DRAW_LIMIT];
    struct files_draw pending;
    char program[PATH_MAX];
    int visible, count[2], received, receiving, changed;
    int program_length, run_requested;
};

void files_render_line(const struct files_surface *surface, unsigned short *pixels,
                       int x, int y, int left, int right);
void files_receive(struct files_surface *surface, const unsigned char *bytes, int count);

#endif
