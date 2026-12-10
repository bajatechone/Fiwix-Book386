#include <fiwix/book386gfx.h>
#include <fiwix/errno.h>
#include <fiwix/fcntl.h>
#include <fiwix/font.h>
#include <fiwix/ioctl.h>
#include <fiwix/kd.h>
#include <fiwix/signal.h>
#include <fiwix/termios.h>
#include <fiwix/time.h>
#include <fiwix/unistd.h>
#include "desktop-input.h"
#include "desktop-login.h"
#include "desktop-files.h"
#include "desktop-dos.h"
#include "dos-display.h"

#define WIDTH 640
#define HEIGHT 480
#define COLS 40
#define FILES_COLS 64
#define MAX_COLS 79
#define ROWS 24
#define CELL_W 8
#define CELL_H 12
#define TERM_X 32
#define TERM_BG 0x0021
#define TERM_FG 0x87f2
#define DESKTOP_BG 0x0042
#define PANEL_BG 0x08e4
#define ACCENT 0x25ca
#define TITLE_H 22
#define FRAME 2
#define WINDOW_COUNT 4
#define ICON_X 12
#define ICON_TOP 42
#define ICON_STEP 66
#define ICON_W 92
#define FOOTER_TOP 446
#define MAX_ROWS ((FOOTER_TOP - TITLE_H - FRAME) / CELL_H)
#define APPS_RIGHT 96
#define TASK_W 104
#define DESKTOP_ICON_X 444
#define DESKTOP_ICON_W 96
#define DESKTOP_ICON_STEP 60
#define MENU_WIDTH 200
#define MENU_ITEM_HEIGHT 24
#define MENU_HINT_HEIGHT 22
#define MENU_HEIGHT (2 + APP_COUNT * MENU_ITEM_HEIGHT + MENU_HINT_HEIGHT)
#define ARROW_W 12
#define ARROW_H 16
#define EXIT_KEY DESKTOP_EVENT
#define APP_SETUP_FAILED 125

extern struct fbcon_font_desc font_lat9_8x16;
static unsigned short pixels[WIDTH];

enum app { APP_TERMINAL, APP_SYSTEM_INFO, APP_FILES, APP_DOS, APP_COUNT };
static const char *const app_names[] = { "Terminal", "System Info", "Files", "DOS" };
enum menu_type { APPS_MENU, DESKTOP_MENU, NEW_MENU, ITEM_MENU };
static enum menu_type menu_type;
static int menu_x, menu_y;
static int menu_selection = -1;
static struct desktop_item desktop_items[DESKTOP_ITEMS];
static int desktop_count, selected_icon = -1;
static unsigned int icon_click_time;
static int order[WINDOW_COUNT] = { 0, 1, 2, 3 };
static const struct desktop_account *session_account;
static const char *session_env[9] = { "TERM=dumb", "PATH=/bin:/usr/bin", "PS1=book386$ " };
static int seat_mouse_fd = -1;

static int menu_items(enum menu_type type)
{
    return type == APPS_MENU ? APP_COUNT : 3;
}

static int menu_height(enum menu_type type)
{
    return 2 + menu_items(type) * MENU_ITEM_HEIGHT + MENU_HINT_HEIGHT;
}
struct frame_bounds {
    int x, y, width, height;
};

static struct frame_bounds ghost = { .x = -1 };

struct terminal {
    int master, child;
    int event_fd, size_pending;
    enum app app;
    int x, y, hidden, maximized;
    int saved_x, saved_y;
    int cols, rows;
    int row, col;
    enum { TEXT, ESCAPE, CSI } sequence;
    unsigned char cells[MAX_ROWS][MAX_COLS];
    int dirty_left[MAX_ROWS], dirty_right[MAX_ROWS];
    struct files_surface files;
};

static struct terminal terminals[WINDOW_COUNT];

static struct {
    int fd, x, y;
    int length, received, buttons;
    unsigned char packet[4];
} mouse = { .fd = -1, .x = WIDTH / 2, .y = HEIGHT / 2 };

static int sys5(int n, int a, int b, int c, int d, int e)
{
    int result;
    __asm__ volatile("int $0x80" : "=a"(result)
                     : "0"(n), "b"(a), "c"(b), "d"(c), "S"(d), "D"(e) : "memory");
    return result;
}

static int sys(int n, int a, int b, int c)
{
    return sys5(n, a, b, c, 0, 0);
}

static void fill(int left, int right, unsigned short color)
{
    for (int x = left; x < right; x++)
        pixels[x] = color;
}

static void glyph(int x, int line, int height, unsigned char ch, unsigned short color)
{
    const unsigned char *font = font_lat9_8x16.data + ch * 16;
    unsigned char bits = 0;
    if (height == CELL_H) {
        int start = line * 16 / CELL_H;
        bits = font[start];
        if ((line + 1) * 16 / CELL_H - start == 2)
            bits |= font[start + 1];
    } else {
        bits = font[line];
    }

    for (int bit = 0; bit < CELL_W; bit++) {
        if (bits & (0x80 >> bit))
            pixels[x + bit] = color;
    }
}

static void label(int y, int top, int x, const char *text)
{
    if (y < top || y >= top + CELL_H)
        return;
    for (; *text; text++, x += CELL_W)
        glyph(x, y - top, CELL_H, *text, 0xffff);
}

static int columns(const struct terminal *term)
{
    return term->maximized ? MAX_COLS : term->cols;
}

static int rows(const struct terminal *term)
{
    return term->maximized ? ROWS : term->rows;
}

static int cell_height(const struct terminal *term)
{
    return term->maximized ? 16 : CELL_H;
}

static int window_width(const struct terminal *term)
{
    return columns(term) * CELL_W + FRAME * 2;
}

static int window_height(const struct terminal *term)
{
    return TITLE_H + rows(term) * cell_height(term) + FRAME;
}

static void paint_pointer(int y, int left, int right)
{
    static const char arrow[ARROW_H][ARROW_W + 1] = {
        "X           ",
        "XX          ",
        "X.X         ",
        "X..X        ",
        "X...X       ",
        "X....X      ",
        "X.....X     ",
        "X......X    ",
        "X.......X   ",
        "X........X  ",
        "X.....XXXXX ",
        "X..X..X     ",
        "X.X X..X    ",
        "XX  X..X    ",
        "X    X..X   ",
        "     XXXX   ",
    };
    if (mouse.fd < 0 || y < mouse.y || y >= mouse.y + ARROW_H ||
        right <= mouse.x || left >= mouse.x + ARROW_W)
        return;
    for (int x = left > mouse.x ? left : mouse.x; x < right && x < mouse.x + ARROW_W; x++) {
        char color = arrow[y - mouse.y][x - mouse.x];
        if (color != ' ')
            pixels[x] = color == 'X' ? 0x0000 : 0xffff;
    }
}

static void paint_menu(int y, int left, int right)
{
    static const char *const desktop_names[] = { "New >", "Open Desktop", "Refresh" };
    static const char *const new_names[] = { "Shortcut", "Text Document", "Folder" };
    static const char *const item_names[] = { "Open", "Open Desktop", "Refresh" };
    int x = menu_x, top = menu_y;
    int height = menu_height(menu_type);
    if (menu_selection < 0 || y < top || y >= top + height ||
        right <= x || left >= x + MENU_WIDTH)
        return;
    int full = 1;
    for (int i = 0; i < WINDOW_COUNT; i++) {
        if (terminals[i].master < 0)
            full = 0;
    }
    int hint_top = top + 1 + menu_items(menu_type) * MENU_ITEM_HEIGHT;
    fill(x, x + MENU_WIDTH, 0xdefb);
    if (y >= top + 1 && y < hint_top) {
        int item = (y - top - 1) / MENU_ITEM_HEIGHT;
        const char *const *names = menu_type == APPS_MENU ? app_names : menu_type == DESKTOP_MENU ?
            desktop_names : menu_type == NEW_MENU ? new_names : item_names;
        fill(x + 1, x + MENU_WIDTH - 1, item == menu_selection ? 0x1326 : PANEL_BG);
        label(y, top + 5 + item * MENU_ITEM_HEIGHT, x + CELL_W, names[item]);
    } else if (y >= hint_top && y < top + height - 1) {
        fill(x + 1, x + MENU_WIDTH - 1, TERM_BG);
        label(y, hint_top + 3, x + CELL_W,
              full ? "Close a window first" : "Arrows / Enter / Esc");
    }
}

static int upload(int display, int pitch, int y, int left, int right)
{
    int offset = y * pitch + left * 2;
    int bytes = (right - left) * 2;
    paint_menu(y, left, right);
    if (ghost.x >= 0 && left < ghost.x + ghost.width && right > ghost.x) {
        int bottom = ghost.y + ghost.height;
        if (y >= ghost.y && y < ghost.y + TITLE_H) {
            fill(ghost.x, ghost.x + ghost.width, ACCENT);
            fill(ghost.x + 1, ghost.x + ghost.width - 1, PANEL_BG);
            label(y, ghost.y + 3, ghost.x + 8, "Window outline");
        } else if (y >= bottom - FRAME && y < bottom) {
            fill(ghost.x, ghost.x + ghost.width, ACCENT);
        }
    }
    paint_pointer(y, left, right);
    if (sys(SYS_lseek, display, offset, 0) != offset)
        return -1;
    return sys(SYS_write, display, (int)(pixels + left), bytes) == bytes ? 0 : -1;
}

static int cursor_column(const struct terminal *term)
{
    return term->col < columns(term) ? term->col : columns(term) - 1;
}

static void mark_cell(struct terminal *term, int y, int x)
{
    if (x < term->dirty_left[y])
        term->dirty_left[y] = x;
    if (x >= term->dirty_right[y])
        term->dirty_right[y] = x + 1;
}

static void next_line(struct terminal *term)
{
    int count = rows(term);
    if (term->row < count - 1) {
        term->row++;
        return;
    }
    for (int y = 0; y < count; y++) {
        for (int x = 0; x < MAX_COLS; x++)
            term->cells[y][x] = y == count - 1 ? ' ' : term->cells[y + 1][x];
        term->dirty_left[y] = 0;
        term->dirty_right[y] = columns(term);
    }
}

static void put_byte(struct terminal *term, unsigned char ch)
{
    if (term->sequence == ESCAPE) {
        term->sequence = ch == '[' ? CSI : TEXT;
        if (term->app == APP_FILES && ch == 'c') {
            term->row = term->col = 0;
            for (int y = 0; y < MAX_ROWS; y++) {
                for (int x = 0; x < MAX_COLS; x++)
                    term->cells[y][x] = ' ';
                term->dirty_left[y] = 0;
                term->dirty_right[y] = columns(term);
            }
        }
        return;
    }
    if (term->sequence == CSI) {
        if (ch >= '@' && ch <= '~')
            term->sequence = TEXT;
        return;
    }
    switch (ch) {
    case '\033':
        term->sequence = ESCAPE;
        break;
    case '\r':
        term->col = 0;
        break;
    case '\n':
        if (term->col == columns(term))
            term->col--;
        next_line(term);
        break;
    case '\b':
        if (term->col)
            term->col--;
        break;
    case '\t':
        term->col = (term->col + 8) & ~7;
        if (term->col >= columns(term))
            term->col = columns(term) - 1;
        break;
    default:
        if (ch >= ' ' && ch != 127) {
            if (term->col == columns(term)) {
                term->col = 0;
                next_line(term);
            }
            term->cells[term->row][term->col] = ch;
            mark_cell(term, term->row, term->col);
            term->col++;
        }
        break;
    }
}

static void paint_cells(const struct terminal *term, int y, int line,
                        int first, int end, int focused)
{
    int cursor = focused && term->app == APP_TERMINAL &&
        y == term->row && line >= cell_height(term) - 2 ? cursor_column(term) : -1;
    int origin = term->x + FRAME;
    int height = cell_height(term);

    fill(origin + first * CELL_W, origin + end * CELL_W, TERM_BG);
    for (int col = first; col < end; col++) {
        int px = origin + col * CELL_W;
        if (col == cursor)
            fill(px, px + CELL_W, TERM_FG);
        else
            glyph(px, line, height, term->cells[y][col], TERM_FG);
    }
}

static void paint_frame_line(int y, int left, int right, int focus);

static void paint_graphics(const struct terminal *term, int origin, int line, int left, int right)
{
    if (term->app == APP_DOS)
        dos_render_line(pixels, origin, line, left, right, columns(term) * CELL_W,
                        rows(term) * cell_height(term));
    else
        files_render_line(&term->files, pixels, origin, line, left, right);
}

static int draw_output(int display, int pitch, struct terminal *term, int focus)
{
    if (term->hidden)
        return 0;
    int height = cell_height(term);
    if (term->event_fd >= 0) {
        int changed = term->app == APP_DOS ? dos_surface_changed() : term->files.changed;
        if (!changed)
            return 0;
        term->files.changed = 0;
        int origin = term->x + FRAME;
        int left = origin, right = left + columns(term) * CELL_W;
        int top = term->y + TITLE_H, bottom = top + rows(term) * height;
        int first = top;
        if (changed == DOS_REDRAW_RASTER) {
            /* A packed VGA update changes only the centered image.
             * Leave the surrounding DOS window and its margins alone. */
            left += (right - left - DOS_RASTER_W) / 2;
            right = left + DOS_RASTER_W;
            first += (bottom - top - DOS_RASTER_H) / 2;
            bottom = first + DOS_RASTER_H;
        }
        for (int y = first; y < bottom; y++) {
            if (focus >= 0 && term == &terminals[focus])
                paint_graphics(term, origin, y - top, left, right);
            else
                paint_frame_line(y, left, right, focus);
            if (upload(display, pitch, y, left, right) < 0)
                return -1;
        }
        return 0;
    }
    for (int y = 0; y < rows(term); y++) {
        int first = term->dirty_left[y], end = term->dirty_right[y];
        if (first >= end)
            continue;
        int left = term->x + FRAME + first * CELL_W;
        int right = term->x + FRAME + end * CELL_W;
        for (int line = 0; line < height; line++) {
            int screen_y = term->y + TITLE_H + y * height + line;
            if (focus >= 0 && term == &terminals[focus])
                paint_cells(term, y, line, first, end, 1);
            else
                paint_frame_line(screen_y, left, right, focus);
            if (upload(display, pitch, screen_y, left, right) < 0)
                return -1;
        }
        term->dirty_left[y] = MAX_COLS;
        term->dirty_right[y] = 0;
    }
    return 0;
}

static void paint_title(int y, int index, int focus)
{
    const struct terminal *term = &terminals[index];
    int x = term->x, top = term->y;
    int right = x + window_width(term);
    fill(x, right, ACCENT);
    if (y > top && y < top + TITLE_H - 1) {
        fill(x + 1, right - 1, index == focus ? 0x1347 : PANEL_BG);
        fill(right - 57, right - 40, DESKTOP_BG);
        fill(right - 39, right - 22, DESKTOP_BG);
        fill(right - 21, right - 3, DESKTOP_BG);
        label(y, top + 3, x + 8, term->app == APP_FILES ? "File Manager" : app_names[term->app]);
        label(y, top + 3, right - 53, term->maximized ? "o" : "+");
        label(y, top + 3, right - 35, "_");
        label(y, top + 3, right - 16, "X");
    }
}

static void paint_frame_line(int y, int left, int right, int focus)
{
    static const unsigned short marks[APP_COUNT][8] = {
        { 0xffff, 0x8001, 0x9001, 0x8801, 0x9001, 0x81c1, 0x8001, 0xffff },
        { 0x7ffe, 0x4002, 0x42a2, 0x4102, 0x4102, 0x4382, 0x4002, 0x7ffe },
        { 0x3e00, 0x7fff, 0x4001, 0x7ffd, 0x4005, 0x4009, 0x4011, 0x7ffe },
        { 0x7ffe, 0x4002, 0x5c52, 0x5452, 0x5c42, 0x4002, 0x7ffe, 0x07e0 },
    };
    fill(left, right, y % 16 == 0 ? PANEL_BG : DESKTOP_BG);
    label(y, 9, 12, "BOOK386 // DESKTOP");
    if (left < ICON_X + ICON_W && right > ICON_X) {
        for (int i = 0; i < APP_COUNT; i++) {
            int top = ICON_TOP + i * ICON_STEP;
            if (y >= top && y < top + 40) {
                fill(ICON_X, ICON_X + ICON_W, PANEL_BG);
                label(y, top + 22, ICON_X + 4, app_names[i]);
                if (y >= top + 3 && y < top + 19) {
                    unsigned int mask = marks[i][(y - top - 3) / 2];
                    for (int bit = 0; bit < 16; bit++) {
                        if (mask & (0x8000 >> bit))
                            fill(ICON_X + 5 + bit * 2, ICON_X + 7 + bit * 2, TERM_FG);
                    }
                }
            }
        }
    }
    for (int i = 0; i < desktop_count; i++) {
        int x = DESKTOP_ICON_X + i / 6 * DESKTOP_ICON_W;
        int top = ICON_TOP + i % 6 * DESKTOP_ICON_STEP;
        if (y < top || y >= top + 40 || right <= x || left >= x + DESKTOP_ICON_W - 4)
            continue;
        char name[12];
        for (int n = 0; n < 11; n++) {
            unsigned char ch = desktop_items[i].name[n];
            name[n] = ch && (ch < ' ' || ch > '~') ? '?' : ch;
        }
        name[11] = '\0';
        fill(x, x + DESKTOP_ICON_W - 4, i == selected_icon ? 0x1347 : PANEL_BG);
        label(y, top + 3, x + 4, desktop_items[i].type == 'd' ? "[Folder]" :
              desktop_items[i].type == 'l' ? "[Link]" : "[Text]");
        label(y, top + 22, x + 4, name);
    }
    if (y >= FOOTER_TOP) {
        fill(left, right, y == FOOTER_TOP ? ACCENT : PANEL_BG);
        fill(TERM_X, APPS_RIGHT, DESKTOP_BG);
        label(y, FOOTER_TOP + 8, TERM_X + 4, "F3 Apps");
        for (int i = 0; i < WINDOW_COUNT; i++) {
            if (terminals[i].master >= 0) {
                int x = APPS_RIGHT + 4 + i * TASK_W;
                fill(x, x + TASK_W - 4, i == focus ? 0x1347 : DESKTOP_BG);
                label(y, FOOTER_TOP + 8, x + 4, app_names[terminals[i].app]);
            }
        }
        label(y, FOOTER_TOP + 8, 530, "F6 Focus");
        label(y, FOOTER_TOP + 20, 530, "Log out");
    }
    for (int position = 0; position < WINDOW_COUNT; position++) {
        int i = order[position];
        const struct terminal *term = &terminals[i];
        int x = term->x, top = term->y;
        int window_right = x + window_width(term);
        if (term->master < 0 || term->hidden || right <= x || left >= window_right ||
            y < top || y >= top + window_height(term))
            continue;
        if (y < top + TITLE_H) {
            paint_title(y, i, focus);
        } else {
            fill(x, window_right, ACCENT);
            int line = y - top - TITLE_H;
            int origin = x + FRAME;
            int height = cell_height(term);
            if (term->event_fd >= 0) {
                int lo = left > origin ? left : origin;
                int hi = right < window_right - FRAME ? right : window_right - FRAME;
                if (line < rows(term) * height && lo < hi)
                    paint_graphics(term, origin, line, lo, hi);
                continue;
            }
            int first = left > origin ? (left - origin) / CELL_W : 0;
            int end = right < origin + columns(term) * CELL_W ?
                (right - origin + CELL_W - 1) / CELL_W : columns(term);
            if (line < rows(term) * height && first < end)
                paint_cells(term, line / height, line % height,
                        first, end, i == focus);
        }
    }
}

static int draw_frame(int display, int pitch, int focus)
{
    for (int y = 0; y < HEIGHT; y++) {
        paint_frame_line(y, 0, WIDTH, focus);
        if (upload(display, pitch, y, 0, WIDTH) < 0)
            return -1;
    }
    for (int i = 0; i < WINDOW_COUNT; i++) {
        terminals[i].files.changed = 0;
        for (int y = 0; y < MAX_ROWS; y++) {
            terminals[i].dirty_left[y] = MAX_COLS;
            terminals[i].dirty_right[y] = 0;
        }
    }
    dos_surface_changed();
    return 0;
}

static int draw_region(int display, int pitch, int focus, int x, int y, int width, int height)
{
    int right = x + width < WIDTH ? x + width : WIDTH;
    int bottom = y + height < HEIGHT ? y + height : HEIGHT;

    for (int line = y; line < bottom; line++) {
        paint_frame_line(line, x, right, focus);
        if (upload(display, pitch, line, x, right) < 0)
            return -1;
    }
    return 0;
}

static int draw_outline(int display, int pitch, int focus, const struct frame_bounds *bounds)
{
    if (bounds->x < 0)
        return 0;
    return draw_region(display, pitch, focus, bounds->x, bounds->y, bounds->width, TITLE_H) < 0 ||
        draw_region(display, pitch, focus, bounds->x, bounds->y + bounds->height - FRAME,
                    bounds->width, FRAME) < 0 ? -1 : 0;
}

static int open_slave(int master)
{
    unsigned int number;
    int unlock = 0;
    char path[] = "/dev/pts/0000000000";
    char *name = path + sizeof(path) - 1;

    if (sys(SYS_ioctl, master, TIOCGPTN, (int)&number) < 0 ||
        sys(SYS_ioctl, master, TIOCSPTLCK, (int)&unlock) < 0)
        return -1;
    do {
        *--name = '0' + number % 10;
        number /= 10;
    } while (number);
    /* Put the prefix immediately before the decimal PTY number. */
    const char prefix[] = "/dev/pts/";
    for (int i = sizeof(prefix) - 2; i >= 0; i--)
        *--name = prefix[i];
    return sys(SYS_open, (int)name, O_RDWR | O_NOCTTY, 0);
}

static int set_terminal_size(int fd, int cols, int lines, int height)
{
    struct winsize size = { lines, cols, cols * CELL_W, lines * height };
    return sys(SYS_ioctl, fd, TIOCSWINSZ, (int)&size);
}

static int text_equal(const char *left, const char *right)
{
    while (*left && *left == *right) {
        left++;
        right++;
    }
    return *left == *right;
}

static void close_seat(int display)
{
    sys(SYS_close, display, 0, 0);
    if (seat_mouse_fd >= 0)
        sys(SYS_close, seat_mouse_fd, 0, 0);
    for (int i = 0; i < WINDOW_COUNT; i++) {
        if (terminals[i].master >= 0)
            sys(SYS_close, terminals[i].master, 0, 0);
        if (terminals[i].event_fd >= 0)
            sys(SYS_close, terminals[i].event_fd, 0, 0);
    }
}

static int become_session_user(void)
{
    if (sys(SYS_setgroups, session_account->group_count, (int)session_account->groups, 0) < 0 ||
        sys(SYS_setgid, session_account->gid, 0, 0) < 0 ||
        sys(SYS_setuid, session_account->uid, 0, 0) < 0)
        return -1;
    if (sys(SYS_chdir, (int)session_account->home, 0, 0) < 0)
        return sys(SYS_chdir, (int)"/", 0, 0);
    return 0;
}

static void refresh_desktop(int display)
{
    int stream[2];
    if (sys(SYS_pipe, (int)stream, 0, 0) < 0)
        return;
    int child = sys(SYS_fork, 0, 0, 0);
    if (!child) {
        close_seat(display);
        sys(SYS_close, stream[0], 0, 0);
        int quiet = sys(SYS_open, (int)"/dev/null", O_RDWR, 0);
        if (quiet >= 0 && sys(SYS_dup2, quiet, 0, 0) >= 0 &&
            sys(SYS_dup2, quiet, 2, 0) >= 0 && sys(SYS_dup2, stream[1], 1, 0) >= 0) {
            sys(SYS_close, quiet, 0, 0);
            sys(SYS_close, stream[1], 0, 0);
            if (become_session_user() == 0) {
                const char *args[] = { "book386-files", "--desktop", "--list", 0 };
                sys(SYS_execve, (int)"/usr/bin/book386-files", (int)args, (int)session_env);
            }
        }
        sys(SYS_exit, APP_SETUP_FAILED, 0, 0);
    }
    sys(SYS_close, stream[1], 0, 0);
    if (child > 0) {
        desktop_count = 0;
        selected_icon = -1;
        while (desktop_count < DESKTOP_ITEMS) {
            struct desktop_item *item = &desktop_items[desktop_count];
            int used = 0;
            while (used < (int)sizeof(*item)) {
                int received = sys(SYS_read, stream[0], (int)((char *)item + used), sizeof(*item) - used);
                if (received == -EINTR)
                    continue;
                if (received <= 0)
                    break;
                used += received;
            }
            if (used != sizeof(*item))
                break;
            item->name[sizeof(item->name) - 1] = '\0';
            desktop_count++;
        }
        int status;
        while (sys(SYS_waitpid, child, (int)&status, 0) == -EINTR) {}
    }
    sys(SYS_close, stream[0], 0, 0);
}

static void run_app(int display, int slave, const struct terminal *term, const char *program)
{
    const char *shell = session_account->shell;
    const char *basename = shell;
    for (const char *ch = shell; *ch; ch++) {
        if (*ch == '/')
            basename = ch + 1;
    }
    const char *shell_args[] = { basename, "-i", 0, 0 };
    if (text_equal(basename, "sh") || text_equal(basename, "bash")) {
        shell_args[1] = "--noediting";
        shell_args[2] = "-i";
    }
    const char *info_args[] = { "book386-system-info", 0 };
    close_seat(display);
    if (sys(SYS_setsid, 0, 0, 0) >= 0 &&
        sys(SYS_ioctl, slave, TIOCSCTTY, 0) >= 0 &&
        set_terminal_size(slave, term->cols, term->rows, CELL_H) >= 0 &&
        sys(SYS_dup2, slave, 0, 0) >= 0 &&
        sys(SYS_dup2, slave, 1, 0) >= 0 &&
        sys(SYS_dup2, slave, 2, 0) >= 0) {
        sys(SYS_close, slave, 0, 0);
        if (become_session_user() == 0) {
            if (term->app == APP_SYSTEM_INFO)
                sys(SYS_execve, (int)"/usr/bin/book386-system-info", (int)info_args, (int)session_env);
            else if (program) {
                const char *args[] = { program, 0 };
                sys(SYS_execve, (int)program, (int)args, (int)session_env);
            } else
                sys(SYS_execve, (int)shell, (int)shell_args, (int)session_env);
        }
    }
    sys(SYS_exit, APP_SETUP_FAILED, 0, 0);
}

static int start_graphics(int display, struct terminal *term, const char *action, const char *item)
{
    int input[2], output[2];
    if (sys(SYS_pipe, (int)input, 0, 0) < 0)
        return -1;
    if (sys(SYS_pipe, (int)output, 0, 0) < 0) {
        sys(SYS_close, input[0], 0, 0);
        sys(SYS_close, input[1], 0, 0);
        return -1;
    }
    term->master = output[0];
    term->event_fd = input[1];
    term->child = sys(SYS_fork, 0, 0, 0);
    if (!term->child) {
        close_seat(display);
        int quiet = sys(SYS_open, (int)"/dev/null", O_WRONLY, 0);
        if (quiet >= 0 && sys(SYS_setsid, 0, 0, 0) >= 0 &&
            sys(SYS_dup2, input[0], 0, 0) >= 0 &&
            sys(SYS_dup2, output[1], 1, 0) >= 0 &&
            sys(SYS_dup2, quiet, 2, 0) >= 0) {
            sys(SYS_close, quiet, 0, 0);
            sys(SYS_close, input[0], 0, 0);
            sys(SYS_close, output[1], 0, 0);
            if (become_session_user() == 0) {
                if (term->app == APP_DOS) {
                    const char *args[] = { "book386-dos", "--gui", "dos.img", 0 };
                    sys(SYS_execve, (int)"/usr/bin/book386-dos", (int)args, (int)session_env);
                } else {
                    const char *args[] = { "book386-files", "--gui", action ? "--desktop" : 0, action, item, 0 };
                    sys(SYS_execve, (int)"/usr/bin/book386-files", (int)args, (int)session_env);
                }
            }
        }
        sys(SYS_exit, APP_SETUP_FAILED, 0, 0);
    }
    sys(SYS_close, input[0], 0, 0);
    sys(SYS_close, output[1], 0, 0);
    if (term->child <= 0) {
        sys(SYS_close, term->master, 0, 0);
        sys(SYS_close, term->event_fd, 0, 0);
        term->master = term->event_fd = -1;
        return -1;
    }
    sys(SYS_fcntl, term->event_fd, F_SETFL, O_NONBLOCK);
    term->files.visible = term->files.count[0] = term->files.count[1] = 0;
    term->files.received = term->files.receiving = term->files.changed = 0;
    term->files.program_length = term->files.run_requested = 0;
    if (term->app == APP_DOS)
        dos_surface_reset();
    term->size_pending = 1;
    return 0;
}

static int start_pty(int display, struct terminal *term, const char *program)
{
    term->master = sys(SYS_open, (int)"/dev/ptmx", O_RDWR | O_NOCTTY, 0);
    if (term->master < 0)
        return -1;
    int slave = open_slave(term->master);
    if (slave >= 0) {
        term->child = sys(SYS_fork, 0, 0, 0);
        if (!term->child)
            run_app(display, slave, term, program);
        sys(SYS_close, slave, 0, 0);
        if (term->child > 0)
            return 0;
    }
    sys(SYS_close, term->master, 0, 0);
    term->master = -1;
    return -1;
}

static int start_app(int display, int index, enum app app, const char *desktop_action, const char *item_name)
{
    struct terminal *term = &terminals[index];
    term->app = app;
    int graphics = app == APP_FILES || app == APP_DOS;
    term->cols = graphics ? FILES_COLS : COLS;
    term->rows = ROWS;
    term->event_fd = -1;
    int result = graphics ? start_graphics(display, term, desktop_action, item_name) :
        start_pty(display, term, item_name);
    if (result < 0)
        return -1;
    term->x = 118 + index * 54;
    int max_x = WIDTH - term->cols * CELL_W - FRAME * 2 - 4;
    if (term->x > max_x)
        term->x = max_x;
    term->y = 40 + index * 25;
    term->hidden = 0;
    term->maximized = 0;
    term->row = term->col = 0;
    term->sequence = TEXT;
    for (int y = 0; y < MAX_ROWS; y++) {
        for (int x = 0; x < MAX_COLS; x++)
            term->cells[y][x] = ' ';
    }
    return 0;
}

static void stop_terminal(struct terminal *term)
{
    int foreground, status;

    if (term->child > 0) {
        /* A guest program can change the PTY's foreground group. Only
         * signal it if its leader belongs to this terminal's session. */
        if (term->event_fd >= 0 && sys(SYS_getsid, term->child, 0, 0) == term->child)
            sys(SYS_kill, -term->child, SIGKILL, 0);
        else if (sys(SYS_ioctl, term->master, TIOCGPGRP, (int)&foreground) == 0 &&
            foreground > 1 && sys(SYS_getsid, foreground, 0, 0) == term->child)
            sys(SYS_kill, -foreground, SIGKILL, 0);
        sys(SYS_kill, term->child, SIGKILL, 0);
        int waited;
        do {
            waited = sys(SYS_waitpid, term->child, (int)&status, 0);
        } while (waited == -EINTR || (waited > 0 && (status & 0xff) == 0x7f));
        term->child = 0;
    }
    sys(SYS_close, term->master, 0, 0);
    term->master = -1;
    if (term->event_fd >= 0)
        sys(SYS_close, term->event_fd, 0, 0);
    term->event_fd = -1;
}

/* Keep Fiwix's console escape sequences out of the PTY. Forward other keys,
 * including incomplete sequences once the keyboard has been quiet briefly. */
struct keys {
    unsigned char bytes[5];
    int count;
    unsigned int last_input;
};

enum action {
    KEY_ERROR = -1, KEY_INPUT, KEY_NEW, KEY_SWITCH, KEY_EXIT, KEY_CLOSE_DOS,
    KEY_APPS, KEY_UP, KEY_DOWN, KEY_ACCEPT
};

struct desktop_ui {
    int repaint;
    int focus;
    int menu_dirty;
    int dragging, grab_x, grab_y, edges, logout;
    int refresh_items;
};

enum window_edge { LEFT_EDGE = 1, RIGHT_EDGE = 2, TOP_EDGE = 4, BOTTOM_EDGE = 8 };

static int files_event(struct terminal *term, int type, int x, int y, int value)
{
    struct files_event event = { type, x, y, value };
    return sys(SYS_write, term->event_fd, (int)&event, sizeof(event)) == sizeof(event);
}

static unsigned int desktop_milliseconds(void)
{
    struct timeval clock;
    if (sys(SYS_gettimeofday, (int)&clock, 0, 0) < 0)
        return 0;
    return (unsigned int)clock.tv_sec * 1000 + clock.tv_usec / 1000;
}

struct dos_keyboard {
    struct terminal *term, *target;
    unsigned char down[128], sent[128];
    int child, extended, skip, pending;
};

static void dos_keyboard_flush(struct dos_keyboard *keyboard)
{
    if (!keyboard->pending || !keyboard->target)
        return;
    if (keyboard->target->child != keyboard->child) {
        keyboard->target = 0;
        keyboard->pending = 0;
        return;
    }
    for (unsigned int scan = 1; scan < sizeof(keyboard->down); scan++) {
        if (keyboard->down[scan] == keyboard->sent[scan])
            continue;
        if (!files_event(keyboard->target, DOS_KEY_SCAN, 0, 0,
                         scan | (keyboard->down[scan] ? 0 : 0x80)))
            return;
        keyboard->sent[scan] = keyboard->down[scan];
    }
    keyboard->pending = 0;
}

static void dos_keyboard_focus(struct dos_keyboard *keyboard, struct terminal *term)
{
    if (keyboard->term == term)
        return;
    if (sys(SYS_ioctl, 0, KDSKBMODE, term ? K_RAW : K_XLATE) < 0)
        return;
    if (term && (term != keyboard->target || term->child != keyboard->child)) {
        *keyboard = (struct dos_keyboard){ .term = term, .target = term, .child = term->child };
        return;
    }
    keyboard->term = term;
    keyboard->extended = keyboard->skip = 0;
    if (!term) {
        for (unsigned int scan = 1; scan < sizeof(keyboard->down); scan++)
            keyboard->down[scan] = 0;
        keyboard->pending = 1;
        dos_keyboard_flush(keyboard);
    }
}

static enum action dos_keyboard_key(struct dos_keyboard *keyboard, unsigned char byte)
{
    if (keyboard->skip) {
        keyboard->skip--;
        return KEY_INPUT;
    }
    if (byte == 0xe1) { /* Pause's set-1 sequence has no ordinary break code. */
        keyboard->skip = 5;
        return KEY_INPUT;
    }
    if (byte == 0xe0) {
        keyboard->extended = 1;
        return KEY_INPUT;
    }
    unsigned int scan = byte & 0x7f;
    int extended = keyboard->extended;
    keyboard->extended = 0;
    if (!scan || (extended && (scan == 0x2a || scan == 0x36 || scan == 0x37)))
        return KEY_INPUT;
    /* The DOS monitor exposes an XT keyboard. Both arrow clusters use
     * the same base scan codes; discard typematic makes of held keys. */
    int down = !(byte & 0x80);
    if (!extended && down) {
        if (scan == 0x3c) return KEY_NEW;
        if (scan == 0x3d) return KEY_APPS;
        if (scan == 0x40) return KEY_SWITCH;
        if (scan == 0x1b && keyboard->down[0x1d]) return KEY_CLOSE_DOS;
    }
    if (keyboard->down[scan] != down) {
        keyboard->down[scan] = down;
        if (files_event(keyboard->term, DOS_KEY_SCAN, 0, 0, byte))
            keyboard->sent[scan] = down;
        else
            keyboard->pending = 1;
    }
    return KEY_INPUT;
}

static int send_keys(struct terminal *term, struct keys *keys)
{
    int count = keys->count;
    keys->count = 0;
    if (!term || !count)
        return KEY_INPUT;
    if (term->event_fd >= 0) {
        if (count == 1 && keys->bytes[0] == '\033') {
            files_event(term, FILES_KEY, 0, 0, FILES_ESCAPE_KEY);
            return KEY_INPUT;
        }
        for (int i = 0; i < count; i++)
            files_event(term, FILES_KEY, 0, 0, keys->bytes[i]);
        return KEY_INPUT;
    }
    int result = sys(SYS_write, term->master, (int)keys->bytes, count);
    return result == count || result == -EIO || result == -EINTR ? KEY_INPUT : KEY_ERROR;
}

static enum action terminal_key(struct terminal *term, struct keys *keys, unsigned char ch)
{
    static const struct {
        const char *sequence;
        enum action action;
        int menu_only;
    } shortcuts[] = {
        { "\033[[B", KEY_NEW, 0 },
        { "\033[[C", KEY_APPS, 0 },
        { "\033[17~", KEY_SWITCH, 0 },
        { "\033[A", KEY_UP, 1 },
        { "\033[B", KEY_DOWN, 1 },
    };

    if (ch == EXIT_KEY) {
        keys->count = 0;
        return term && term->app == APP_DOS && menu_selection < 0 ? KEY_CLOSE_DOS : KEY_EXIT;
    }
    if (menu_selection >= 0 && (ch == '\r' || ch == '\n')) {
        keys->count = 0;
        return KEY_ACCEPT;
    }
    keys->bytes[keys->count++] = ch;
    for (unsigned int i = 0; i < sizeof(shortcuts) / sizeof(shortcuts[0]); i++) {
        if (shortcuts[i].menu_only && menu_selection < 0)
            continue;
        const char *sequence = shortcuts[i].sequence;
        int n = 0;
        while (n < keys->count && keys->bytes[n] == sequence[n])
            n++;
        if (n == keys->count) {
            if (sequence[n])
                return KEY_INPUT;
            keys->count = 0;
            return shortcuts[i].action;
        }
    }
    if (menu_selection >= 0) {
        keys->count = 0;
        return KEY_INPUT;
    }
    return send_keys(term, keys);
}

static void select_menu_item(struct desktop_ui *ui, int item)
{
    if (menu_selection != item) {
        menu_selection = item;
        ui->menu_dirty = 1;
    }
}

static void show_menu(struct desktop_ui *ui, enum menu_type type, int x, int y)
{
    if (x + MENU_WIDTH > WIDTH)
        x = WIDTH - MENU_WIDTH;
    int height = menu_height(type);
    if (y + height > FOOTER_TOP)
        y = FOOTER_TOP - height;
    if ((menu_selection >= 0 || ui->menu_dirty) && (x != menu_x || y != menu_y || type != menu_type))
        ui->repaint = 1;
    menu_type = type;
    menu_x = x;
    menu_y = y;
    menu_selection = 0;
    ui->menu_dirty = 1;
}

static void focus_terminal(struct desktop_ui *ui, int focus)
{
    if (focus < 0 || terminals[focus].master < 0 || focus == ui->focus)
        return;
    int position = 0;
    while (order[position] != focus)
        position++;
    for (; position + 1 < WINDOW_COUNT; position++)
        order[position] = order[position + 1];
    order[position] = focus;
    terminals[focus].hidden = 0;
    ui->focus = focus;
    ui->repaint = 1;
}

static void window_removed(struct desktop_ui *ui, int index)
{
    if (terminals[index].master < 0 && terminals[index].app == APP_FILES)
        ui->refresh_items = 1;
    if (ui->dragging == index) {
        ui->dragging = -1;
        ghost.x = -1;
    }
    if (ui->focus == index) {
        ui->focus = -1;
        for (int n = WINDOW_COUNT - 1; n >= 0; n--) {
            int i = order[n];
            if (terminals[i].master >= 0 && !terminals[i].hidden) {
                focus_terminal(ui, i);
                break;
            }
        }
    }
    ui->repaint = 1;
}

static void resize_contents(struct terminal *term)
{
    if (term->event_fd >= 0) {
        term->size_pending = 1;
        return;
    }
    if (term->row >= rows(term)) {
        int skip = term->row - rows(term) + 1;
        for (int y = 0; y < rows(term); y++) {
            for (int x = 0; x < MAX_COLS; x++)
                term->cells[y][x] = term->cells[y + skip][x];
        }
        term->row = rows(term) - 1;
    }
    if (term->col > columns(term))
        term->col = columns(term);
    set_terminal_size(term->master, columns(term), rows(term), cell_height(term));
}

static void toggle_maximized(struct desktop_ui *ui, int index)
{
    struct terminal *term = &terminals[index];
    if (term->maximized) {
        term->x = term->saved_x;
        term->y = term->saved_y;
    } else {
        term->saved_x = term->x;
        term->saved_y = term->y;
        term->x = (WIDTH - MAX_COLS * CELL_W - FRAME * 2) / 2;
        term->y = 24;
    }
    term->maximized = !term->maximized;
    resize_contents(term);
    focus_terminal(ui, index);
    ui->repaint = 1;
}

static void launch_app(int display, struct desktop_ui *ui, enum app app,
                       const char *desktop_action, const char *item_name)
{
    if (app == APP_DOS) {
        for (int i = 0; i < WINDOW_COUNT; i++) {
            if (terminals[i].master >= 0 && terminals[i].app == APP_DOS) {
                select_menu_item(ui, -1);
                focus_terminal(ui, i);
                return;
            }
        }
    }
    for (int i = 0; i < WINDOW_COUNT; i++) {
        if (terminals[i].master < 0) {
            if (start_app(display, i, app, desktop_action, item_name) == 0) {
                select_menu_item(ui, -1);
                focus_terminal(ui, i);
            }
            return;
        }
    }
    show_menu(ui, APPS_MENU, TERM_X, FOOTER_TOP - MENU_HEIGHT);
}

static void activate_menu(int display, struct desktop_ui *ui, int item)
{
    static const char *const new_actions[] = { "--new-link", "--new-file", "--new-folder" };
    if (menu_type == APPS_MENU) {
        launch_app(display, ui, item, 0, 0);
    } else if (menu_type == NEW_MENU) {
        launch_app(display, ui, APP_FILES, new_actions[item], 0);
    } else if (item == 0 && menu_type == DESKTOP_MENU) {
        show_menu(ui, NEW_MENU, menu_x, menu_y);
    } else if (item == 0 && selected_icon >= 0 && selected_icon < desktop_count) {
        launch_app(display, ui, APP_FILES, "--item", desktop_items[selected_icon].name);
    } else if (item == 1) {
        launch_app(display, ui, APP_FILES, "--open", 0);
    } else if (item == 2) {
        select_menu_item(ui, -1);
        ui->refresh_items = 1;
    }
}

static void desktop_shortcut(int display, struct desktop_ui *ui, enum action action)
{
    switch (action) {
    case KEY_CLOSE_DOS:
        stop_terminal(&terminals[ui->focus]);
        window_removed(ui, ui->focus);
        break;
    case KEY_NEW:
        launch_app(display, ui, APP_TERMINAL, 0, 0);
        break;
    case KEY_SWITCH:
        select_menu_item(ui, -1);
        for (int step = 1; step <= WINDOW_COUNT; step++) {
            int index = (ui->focus + step) % WINDOW_COUNT;
            if (terminals[index].master >= 0) {
                focus_terminal(ui, index);
                break;
            }
        }
        break;
    case KEY_APPS:
        if (menu_selection >= 0)
            select_menu_item(ui, -1);
        else
            show_menu(ui, APPS_MENU, TERM_X, FOOTER_TOP - MENU_HEIGHT);
        break;
    case KEY_UP:
    case KEY_DOWN:
        select_menu_item(ui, (menu_selection + (action == KEY_UP ? menu_items(menu_type) - 1 : 1)) %
                         menu_items(menu_type));
        break;
    case KEY_ACCEPT:
        activate_menu(display, ui, menu_selection);
        break;
    default:
        break;
    }
}

static void use_mouse(int fd)
{
    if (fd < 0 || sys(SYS_fcntl, fd, F_GETFD, 0) < 0)
        return;
    int id = sys(SYS_ioctl, fd, PSAUX_GETID, 0);
    switch (id) {
    case 0:
        mouse.length = 3;
        break;
    case 3:
    case 4:
        mouse.length = 4;
        break;
    default:
        return;
    }
    mouse.fd = fd;
}

static int ps2_delta(unsigned char data, int negative, int overflow)
{
    if (overflow)
        return negative ? -256 : 255;
    return data - (negative ? 256 : 0);
}

static int screen_coordinate(int coordinate, int limit)
{
    if (coordinate < 0)
        return 0;
    return coordinate < limit ? coordinate : limit - 1;
}

static int bounded_size(int desired, int minimum, int maximum)
{
    return desired < minimum ? minimum : desired > maximum ? maximum : desired;
}

static int window_edges(int x, int y, int width, int height)
{
    const int grip = 5;
    int horizontal = x < grip ? LEFT_EDGE : x >= width - grip ? RIGHT_EDGE : 0;
    int vertical = y < grip ? TOP_EDGE : y >= height - grip ? BOTTOM_EDGE : 0;
    return horizontal | vertical;
}

static struct frame_bounds drag_bounds(const struct desktop_ui *ui, const struct terminal *term)
{
    struct frame_bounds bounds = { term->x, term->y, window_width(term), window_height(term) };
    if (!ui->edges) {
        bounds.x = screen_coordinate(mouse.x - ui->grab_x, WIDTH - bounds.width + 1);
        bounds.y = screen_coordinate(mouse.y - ui->grab_y, FOOTER_TOP - bounds.height + 1);
        return bounds;
    }

    int dx = mouse.x - ui->grab_x, dy = mouse.y - ui->grab_y;
    int right = bounds.x + bounds.width, bottom = bounds.y + bounds.height;
    int min_cols = term->app == APP_DOS ? 40 : term->app == APP_FILES ? 35 :
        term->app == APP_SYSTEM_INFO ? 28 : 20;
    int min_rows = term->app == APP_DOS ? 17 : term->app == APP_FILES ? 16 :
        term->app == APP_SYSTEM_INFO ? 14 : 6;
    if (ui->edges & (LEFT_EDGE | RIGHT_EDGE)) {
        int left_edge = ui->edges & LEFT_EDGE;
        int max_width = left_edge ? right : WIDTH - bounds.x;
        int wanted = bounds.width + (left_edge ? -dx : dx);
        int cols = bounded_size((wanted - FRAME * 2) / CELL_W, min_cols, (max_width - FRAME * 2) / CELL_W);
        bounds.width = cols * CELL_W + FRAME * 2;
        if (left_edge)
            bounds.x = right - bounds.width;
    }
    if (ui->edges & (TOP_EDGE | BOTTOM_EDGE)) {
        int top_edge = ui->edges & TOP_EDGE;
        int max_height = top_edge ? bottom : FOOTER_TOP - bounds.y;
        int wanted = bounds.height + (top_edge ? -dy : dy);
        int lines = bounded_size((wanted - TITLE_H - FRAME) / CELL_H, min_rows, (max_height - TITLE_H - FRAME) / CELL_H);
        bounds.height = TITLE_H + lines * CELL_H + FRAME;
        if (top_edge)
            bounds.y = bottom - bounds.height;
    }
    return bounds;
}

static void click_pointer(int display, struct desktop_ui *ui, int select_only)
{
    if (mouse.y >= FOOTER_TOP) {
        if (select_only)
            return;
        if (mouse.x >= 530 && mouse.y >= FOOTER_TOP + 19) {
            ui->logout = 1;
            return;
        }
        if (mouse.x >= TERM_X && mouse.x < APPS_RIGHT)
            desktop_shortcut(display, ui, KEY_APPS);
        else if (mouse.x >= APPS_RIGHT + 4 && mouse.x < APPS_RIGHT + 4 + WINDOW_COUNT * TASK_W) {
            select_menu_item(ui, -1);
            focus_terminal(ui, (mouse.x - APPS_RIGHT - 4) / TASK_W);
        }
        return;
    }
    if (menu_selection >= 0 && mouse.x >= menu_x && mouse.x < menu_x + MENU_WIDTH &&
        mouse.y >= menu_y && mouse.y < menu_y + menu_height(menu_type)) {
        int item = (mouse.y - menu_y - 1) / MENU_ITEM_HEIGHT;
        if (!select_only && mouse.y > menu_y && item < menu_items(menu_type))
            activate_menu(display, ui, item);
        return;
    }
    select_menu_item(ui, -1);
    for (int n = WINDOW_COUNT - 1; n >= 0; n--) {
        int i = order[n];
        struct terminal *term = &terminals[i];
        int x = mouse.x - term->x, y = mouse.y - term->y;
        int width = window_width(term), height = cell_height(term);
        if (term->master < 0 || term->hidden || x < 0 || x >= width || y < 0 || y >= window_height(term))
            continue;
        if (!select_only && y >= 5 && y < TITLE_H && x >= width - 57 && x < width - 5) {
            if (x >= width - 21)
                stop_terminal(term);
            else if (x >= width - 39)
                term->hidden = 1;
            else {
                toggle_maximized(ui, i);
                return;
            }
            window_removed(ui, i);
        } else {
            focus_terminal(ui, i);
            int edges = window_edges(x, y, width, window_height(term));
            if (!select_only && !term->maximized && (y < TITLE_H || edges)) {
                ui->dragging = i;
                ui->edges = edges;
                ui->grab_x = edges ? mouse.x : x;
                ui->grab_y = edges ? mouse.y : y;
            } else if (term->app == APP_FILES && y >= TITLE_H && y < TITLE_H + rows(term) * height &&
                       x >= FRAME && x < width - FRAME) {
                files_event(term, FILES_CLICK, x - FRAME, y - TITLE_H, select_only);
            }
        }
        return;
    }
    if (!select_only && mouse.x >= ICON_X && mouse.x < ICON_X + ICON_W && mouse.y >= ICON_TOP) {
        int offset = mouse.y - ICON_TOP;
        if (offset / ICON_STEP < APP_COUNT && offset % ICON_STEP < 40)
            launch_app(display, ui, offset / ICON_STEP, 0, 0);
        return;
    }

    int clicked = -1;
    if (mouse.x >= DESKTOP_ICON_X && mouse.x < DESKTOP_ICON_X + 2 * DESKTOP_ICON_W &&
        mouse.y >= ICON_TOP && (mouse.y - ICON_TOP) / DESKTOP_ICON_STEP < 6 &&
        (mouse.y - ICON_TOP) % DESKTOP_ICON_STEP < 40) {
        int index = (mouse.x - DESKTOP_ICON_X) / DESKTOP_ICON_W * 6 +
            (mouse.y - ICON_TOP) / DESKTOP_ICON_STEP;
        if (index < desktop_count)
            clicked = index;
    }
    if (select_only) {
        if (selected_icon != clicked)
            ui->repaint = 1;
        selected_icon = clicked;
        icon_click_time = 0;
        show_menu(ui, clicked < 0 ? DESKTOP_MENU : ITEM_MENU, mouse.x, mouse.y);
    } else if (clicked >= 0) {
        unsigned int time = desktop_milliseconds();
        if (time && selected_icon == clicked && icon_click_time && time - icon_click_time < 500) {
            launch_app(display, ui, APP_FILES, "--item", desktop_items[clicked].name);
            icon_click_time = 0;
        } else {
            selected_icon = clicked;
            icon_click_time = time;
            ui->repaint = 1;
        }
    } else if (selected_icon >= 0) {
        selected_icon = -1;
        icon_click_time = 0;
        ui->repaint = 1;
    }
}

static struct terminal *focused_terminal(const struct desktop_ui *ui)
{
    return ui->focus >= 0 ? &terminals[ui->focus] : 0;
}

static int read_mouse(int display, struct desktop_ui *ui, struct keys *keys)
{
    unsigned char data[64];
    int count = sys(SYS_read, mouse.fd, (int)data, sizeof(data));
    if (count <= 0) {
        if (count != -EAGAIN && count != -EINTR) {
            mouse.fd = -1;
            ui->dragging = -1;
            ghost.x = -1;
            ui->repaint = 1;
        }
        return 0;
    }

    for (int i = 0; i < count; i++) {
        /* Bit 3 is always set in the first byte of a PS/2 movement packet. */
        if (!mouse.received && !(data[i] & 8))
            continue;
        mouse.packet[mouse.received++] = data[i];
        if (mouse.received != mouse.length)
            continue;
        mouse.received = 0;

        unsigned char flags = mouse.packet[0];
        mouse.x = screen_coordinate(mouse.x + ps2_delta(mouse.packet[1], flags & 0x10, flags & 0x40), WIDTH);
        mouse.y = screen_coordinate(mouse.y - ps2_delta(mouse.packet[2], flags & 0x20, flags & 0x80), HEIGHT);
        int buttons = flags & 3;
        int pressed = buttons & ~mouse.buttons;
        if (pressed && ui->dragging < 0) {
            if (menu_selection >= 0)
                keys->count = 0;
            else if (keys->count && send_keys(focused_terminal(ui), keys) < 0)
                return -1;
            click_pointer(display, ui, !(pressed & 1));
        }
        if ((mouse.buttons & 1) && ui->dragging >= 0) {
            struct terminal *term = &terminals[ui->dragging];
            struct frame_bounds bounds = drag_bounds(ui, term);
            if (buttons & 1) {
                ghost = bounds;
            } else {
                if (ui->edges) {
                    term->cols = (bounds.width - FRAME * 2) / CELL_W;
                    term->rows = (bounds.height - TITLE_H - FRAME) / CELL_H;
                    resize_contents(term);
                }
                if (bounds.x != term->x || bounds.y != term->y || ghost.x >= 0 || ui->edges) {
                    term->x = bounds.x;
                    term->y = bounds.y;
                    ui->repaint = 1;
                }
                ui->dragging = -1;
                ghost.x = -1;
            }
        }
        mouse.buttons = buttons;
    }
    return 0;
}

static int read_output(struct terminal *term, int ready)
{
    /* Drain a GUI pipe in one read. Fiwix pipes do not reliably wrap a
     * partially drained full buffer while a writer is still present.
     */
    static unsigned char commands[PIPE_BUF];
    unsigned char data[1024];
    int graphics = term->event_fd >= 0;
    int count = ready ? sys(SYS_read, term->master, (int)(graphics ? commands : data),
                           graphics ? sizeof(commands) : sizeof(data)) : 0;
    int status = 0;

    if (count > 0) {
        if (term->app == APP_DOS) {
            dos_receive(commands, count);
        } else if (graphics) {
            files_receive(&term->files, commands, count);
        } else {
            mark_cell(term, term->row, cursor_column(term));
            for (int i = 0; i < count; i++)
                put_byte(term, data[i]);
            mark_cell(term, term->row, cursor_column(term));
        }
        return 0;
    }
    int waited = sys(SYS_waitpid, term->child, (int)&status, WNOHANG);
    /* Fiwix can return ECHILD from WNOHANG while the shell is still alive. */
    if (waited == term->child && (status & 0xff) != 0x7f) {
        term->child = 0;
        return status == (APP_SETUP_FAILED << 8) ? -1 : 1;
    }
    if (term->event_fd >= 0 && ready && count == 0)
        return 1;
    return count < 0 && count != -EINTR ? (count == -EIO ? 1 : -1) : 0;
}

static int terminal_loop(int display, int pitch)
{
    enum { KEY_SEQUENCE_MS = 60 };
    struct desktop_ui ui = { .repaint = 1, .focus = -1, .dragging = -1 };
    struct keys keys = { 0 };
    struct dos_keyboard dos_keyboard = { 0 };
    int old_x = mouse.x, old_y = mouse.y;
    struct frame_bounds old_ghost = { .x = -1 };

    focus_terminal(&ui, 0);
    for (;;) {
        fd_set ready = { { 0 } };
        struct timeval timeout = { 0, 250000 };
        int nfds = 1;

        if (ui.refresh_items) {
            refresh_desktop(display);
            ui.refresh_items = 0;
            ui.repaint = 1;
        }
        if (ui.repaint && draw_frame(display, pitch, ui.focus) < 0)
            return 1;
        if (!ui.repaint && ui.menu_dirty &&
            draw_region(display, pitch, ui.focus, menu_x, menu_y, MENU_WIDTH, menu_height(menu_type)) < 0)
            return 1;
        if (!ui.repaint && (ghost.x != old_ghost.x || ghost.y != old_ghost.y ||
                            ghost.width != old_ghost.width || ghost.height != old_ghost.height)) {
            if (draw_outline(display, pitch, ui.focus, &old_ghost) < 0 ||
                draw_outline(display, pitch, ui.focus, &ghost) < 0)
                return 1;
        }
        if (!ui.repaint && (mouse.x != old_x || mouse.y != old_y)) {
            if (draw_region(display, pitch, ui.focus, old_x, old_y, ARROW_W, ARROW_H) < 0 ||
                draw_region(display, pitch, ui.focus, mouse.x, mouse.y, ARROW_W, ARROW_H) < 0)
                return 1;
        }
        old_x = mouse.x;
        old_y = mouse.y;
        old_ghost = ghost;
        ui.repaint = 0;
        ui.menu_dirty = 0;
        __FD_SET(0, &ready);
        if (mouse.fd >= 0) {
            __FD_SET(mouse.fd, &ready);
            nfds = mouse.fd + 1;
        }
        for (int i = 0; i < WINDOW_COUNT; i++) {
            struct terminal *term = &terminals[i];
            if (term->master < 0)
                continue;
            if (term->event_fd >= 0 && term->size_pending &&
                files_event(term, FILES_SIZE, columns(term) * CELL_W, rows(term) * cell_height(term), 0))
                term->size_pending = 0;
            if (draw_output(display, pitch, term, ui.focus) < 0)
                return 1;
            __FD_SET(term->master, &ready);
            if (nfds <= term->master)
                nfds = term->master + 1;
        }
        struct terminal *focused = focused_terminal(&ui);
        struct terminal *raw = menu_selection < 0 && focused && focused->app == APP_DOS &&
            dos_surface_scan_keys() ? focused : 0;
        dos_keyboard_focus(&dos_keyboard, raw);
        dos_keyboard_flush(&dos_keyboard);
        if (dos_keyboard.pending)
            timeout.tv_usec = 10000;
        if (dos_keyboard.term)
            keys.count = 0;
        if (keys.count) {
            unsigned int elapsed = desktop_milliseconds() - keys.last_input;
            timeout.tv_usec = elapsed < KEY_SEQUENCE_MS ? (KEY_SEQUENCE_MS - elapsed) * 1000 : 0;
        }
        int selected = sys5(SYS_select, nfds, (int)&ready, 0, 0, (int)&timeout);
        if (selected == -EINTR)
            continue;
        if (selected < 0)
            return 1;

        /* Read at most one chunk per ready window before repainting. */
        for (int i = 0; i < WINDOW_COUNT; i++) {
            struct terminal *term = &terminals[i];
            if (term->master < 0)
                continue;
            int closed = read_output(term, __FD_ISSET(term->master, &ready));
            if (closed) {
                stop_terminal(term);
                if (ui.focus == i)
                    keys.count = 0;
                window_removed(&ui, i);
            } else if (term->event_fd >= 0 && term->files.run_requested) {
                launch_app(display, &ui, APP_TERMINAL, 0, term->files.program);
                term->files.run_requested = 0;
                term->files.program_length = 0;
            }
        }
        /* Graphics output can keep select ready long after the key deadline. */
        if (keys.count && !__FD_ISSET(0, &ready) &&
            desktop_milliseconds() - keys.last_input >= KEY_SEQUENCE_MS) {
            if (menu_selection >= 0) {
                if (keys.count == 1 && keys.bytes[0] == '\033')
                    select_menu_item(&ui, -1);
                keys.count = 0;
            } else if (send_keys(focused_terminal(&ui), &keys) < 0) {
                return 1;
            }
        }
        if (mouse.fd >= 0 && __FD_ISSET(mouse.fd, &ready) && read_mouse(display, &ui, &keys) < 0)
            return 1;
        if (ui.logout)
            return 0;
        if (!__FD_ISSET(0, &ready))
            continue;
        unsigned char input[64];
        int count = sys(SYS_read, 0, (int)input, sizeof(input));
        if (count == -EINTR)
            continue;
        if (count <= 0)
            return count < 0;
        for (int i = 0; i < count; i++) {
            enum action action;
            if (dos_keyboard.term) {
                if (dos_keyboard.term != focused_terminal(&ui) || menu_selection >= 0)
                    break;
                action = dos_keyboard_key(&dos_keyboard, input[i]);
            } else {
                action = terminal_key(focused_terminal(&ui), &keys, input[i]);
            }
            if (action == KEY_EXIT || action == KEY_ERROR)
                return action == KEY_ERROR;
            desktop_shortcut(display, &ui, action);
        }
        if (keys.count)
            keys.last_input = desktop_milliseconds();
    }
}

static void set_environment(char *destination, const char *key, const char *value)
{
    while (*key)
        *destination++ = *key++;
    while ((*destination++ = *value++)) {}
}

static int desktop(int display, int pointer, const struct desktop_account *account)
{
    char home[PATH_MAX + 5], shell[PATH_MAX + 6], user[38], logname[41];
    session_account = account;
    session_env[1] = account->uid == 0 ? "PATH=/sbin:/bin:/usr/sbin:/usr/bin" : "PATH=/bin:/usr/bin";
    set_environment(home, "HOME=", account->home);
    set_environment(shell, "SHELL=", account->shell);
    set_environment(user, "USER=", account->name);
    set_environment(logname, "LOGNAME=", account->name);
    session_env[3] = home;
    session_env[4] = shell;
    session_env[5] = user;
    session_env[6] = logname;

    seat_mouse_fd = pointer;
    mouse.fd = -1;
    mouse.received = mouse.buttons = 0;
    mouse.x = WIDTH / 2;
    mouse.y = HEIGHT / 2;
    menu_selection = -1;
    ghost.x = -1;
    use_mouse(pointer);
    if (mouse.fd >= 0) {
        unsigned char discard[64];
        while (sys(SYS_read, mouse.fd, (int)discard, sizeof(discard)) > 0) {}
    }

    int pitch = sys(SYS_ioctl, display, BOOK386_GFX_PITCH, 0);
    for (int i = 0; i < WINDOW_COUNT; i++) {
        terminals[i].master = terminals[i].event_fd = -1;
        order[i] = i;
    }
    if (pitch < WIDTH * 2)
        return 1;
    refresh_desktop(display);
    if (start_app(display, 0, APP_TERMINAL, 0, 0) < 0)
        return 1;
    int old_sigpipe = sys(SYS_signal, SIGPIPE, (int)SIG_IGN, 0);
    int result = terminal_loop(display, pitch);
    sys(SYS_ioctl, 0, KDSKBMODE, K_XLATE);
    for (int i = 0; i < WINDOW_COUNT; i++) {
        if (terminals[i].master >= 0)
            stop_terminal(&terminals[i]);
    }
    mouse.fd = -1;
    menu_selection = -1;
    ghost.x = -1;
    if (old_sigpipe >= 0)
        sys(SYS_signal, SIGPIPE, old_sigpipe, 0);
    return result;
}

static int paint_login(int display, const char *name, const char *prompt, const char *message)
{
    int pitch = sys(SYS_ioctl, display, BOOK386_GFX_PITCH, 0);
    if (pitch < WIDTH * 2)
        return -1;
    for (int y = *name ? 144 : 0; y < (*name ? 328 : HEIGHT); y++) {
        fill(0, WIDTH, y % 16 == 0 ? PANEL_BG : DESKTOP_BG);
        if (y >= 144 && y < 328) {
            fill(112, 528, ACCENT);
            if (y > 144 && y < 327)
                fill(113, 527, PANEL_BG);
            label(y, 165, 136, "BOOK386 // SIGN IN");
            label(y, 201, 136, prompt);
            label(y, 281, 136, message);
            if (y >= 229 && y < 253) {
                fill(136, 504, TERM_BG);
                label(y, 234, 144, name);
            }
        }
        if (upload(display, pitch, y, 0, WIDTH) < 0)
            return -1;
    }
    return 0;
}

static int greet(void)
{
    if (sys(SYS_geteuid, 0, 0, 0) != 0)
        return 1;
    int display = sys(SYS_open, (int)"/dev/book386-gfx", O_WRONLY, 0);
    if (display < 0)
        return 1;
    int pointer = sys(SYS_open, (int)"/dev/psaux", O_RDONLY | O_NONBLOCK, 0);
    int result = book386_login(display, pointer, paint_login, desktop);
    if (pointer >= 0)
        sys(SYS_close, pointer, 0, 0);
    sys(SYS_close, display, 0, 0);
    return result;
}

void entry(void)
{
    sys(SYS_exit, greet(), 0, 0);
    for (;;) {}
}
