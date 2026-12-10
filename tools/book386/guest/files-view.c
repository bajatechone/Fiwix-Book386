#include <fiwix/errno.h>
#include <fiwix/time.h>
#include <fiwix/unistd.h>
#include "files-view.h"

#define BLACK 0x0000
#define WHITE 0xffff
#define SILVER 0xc618
#define SHADOW 0x7bef
#define BLUE 0x0010
#define MARKED 0xc69f
#define TREE_CURRENT 0xd6bf
#define MENU_H 22
#define TOOL_TOP 22
#define TOOL_H 28
#define TOOL_W 30
#define ADDRESS_TOP 50
#define HEADERS_TOP 73
#define BODY_TOP 94
#define STATUS_H 22
#define ROW_H 16
#define POP_W 192
#define POP_ROW 18

enum popup_kind { NO_POPUP, FILE_POPUP, EDIT_POPUP, VIEW_POPUP, TOOLS_POPUP,
                  ITEM_POPUP, SPACE_POPUP, NEW_POPUP, POPUP_COUNT };
enum view_action { SHOW_NEW = 700, TOGGLE_TREE, NO_ACTION };

struct menu_item {
    const char *label;
    int action, icon;
};

static const struct menu_item file_menu[] = {
    { "Open", '\r', ICON_OPEN }, { "New >", SHOW_NEW, ICON_DOCUMENT },
    { "Copy To...", TOOL_COPY, ICON_COPY }, { "Move To...", TOOL_MOVE, ICON_CUT },
    { "Rename...", TOOL_RENAME, ICON_RENAME }, { "Delete...", TOOL_REMOVE, ICON_DELETE },
    { "Properties...", TOOL_INFO, ICON_INFO }, { "Close", 'q', -1 }
};
static const struct menu_item edit_menu[] = {
    { "Cut", CANCEL, ICON_CUT }, { "Copy", 3, ICON_COPY }, { "Paste", 22, ICON_PASTE },
    { "Mark / Unmark", ' ', -1 }, { "Mark This Page", TOOL_MARK_ALL, -1 },
    { "Clear Marks", TOOL_UNMARK, -1 }
};
static const struct menu_item view_menu[] = {
    { "Folder Tree", TOGGLE_TREE, ICON_FOLDER }, { "Refresh", TOOL_REFRESH, ICON_REFRESH },
    { "Sort by Name", TOOL_NAME_SORT, ICON_SORT }, { "Sort by Size", TOOL_SIZE_SORT, -1 },
    { "Sort by Date", TOOL_DATE_SORT, -1 }, { "Disk Order", TOOL_DISK_ORDER, -1 },
    { "Show / Hide Dotfiles", 'h', -1 }
};
static const struct menu_item tools_menu[] = {
    { "Find Files...", TOOL_SEARCH, ICON_SEARCH }, { "Go to Folder...", TOOL_PATH, ICON_FOLDER },
    { "Parent Folder", '\b', ICON_UP }, { "Home Folder", TOOL_HOME, ICON_FOLDER }
};
static const struct menu_item item_menu[] = {
    { "Open", '\r', ICON_OPEN }, { "Cut", CANCEL, ICON_CUT }, { "Copy", 3, ICON_COPY },
    { "Paste", 22, ICON_PASTE }, { "Copy To...", TOOL_COPY, -1 }, { "Move To...", TOOL_MOVE, -1 },
    { "Rename...", TOOL_RENAME, ICON_RENAME }, { "Delete...", TOOL_REMOVE, ICON_DELETE },
    { "Properties...", TOOL_INFO, ICON_INFO }, { "Mark / Unmark", ' ', -1 }
};
static const struct menu_item space_menu[] = {
    { "New >", SHOW_NEW, ICON_DOCUMENT }, { "Paste", 22, ICON_PASTE },
    { "Refresh", TOOL_REFRESH, ICON_REFRESH }, { "Go to Folder...", TOOL_PATH, ICON_FOLDER }
};
static const struct menu_item new_menu[] = {
    { "Folder...", TOOL_FOLDER, ICON_NEW_FOLDER }, { "Text Document...", TOOL_FILE, ICON_DOCUMENT },
    { "Shortcut...", 'l', ICON_LINK }
};
static const struct menu_item toolbar[] = {
    { "Parent Folder", '\b', ICON_UP }, { "Open", '\r', ICON_OPEN },
    { "New", SHOW_NEW, ICON_NEW_FOLDER }, { "Cut", CANCEL, ICON_CUT },
    { "Copy", 3, ICON_COPY }, { "Paste", 22, ICON_PASTE },
    { "Delete", TOOL_REMOVE, ICON_DELETE }, { "Rename", TOOL_RENAME, ICON_RENAME },
    { "Find", TOOL_SEARCH, ICON_SEARCH }, { "Properties", TOOL_INFO, ICON_INFO },
    { "Sort", 's', ICON_SORT }, { "Refresh", TOOL_REFRESH, ICON_REFRESH }
};

#define COUNT(items) ((int)(sizeof(items) / sizeof((items)[0])))
static const struct {
    const struct menu_item *items;
    int count;
} menus[POPUP_COUNT] = {
    [FILE_POPUP] = { file_menu, COUNT(file_menu) },
    [EDIT_POPUP] = { edit_menu, COUNT(edit_menu) },
    [VIEW_POPUP] = { view_menu, COUNT(view_menu) },
    [TOOLS_POPUP] = { tools_menu, COUNT(tools_menu) },
    [ITEM_POPUP] = { item_menu, COUNT(item_menu) },
    [SPACE_POPUP] = { space_menu, COUNT(space_menu) },
    [NEW_POPUP] = { new_menu, COUNT(new_menu) }
};

struct box {
    int x, y, w, h;
};

static struct {
    enum popup_kind popup;
    struct box menu;
    int tree, last_row, key_sequence, selected;
    unsigned int last_time;
} view = { .tree = 1, .last_row = -1 };

static struct files_draw drawing[FILES_DRAW_LIMIT];
static int queued;

static int sys(int number, int a, int b, int c)
{
    int result;
    __asm__ volatile("int $0x80" : "=a"(result)
                     : "0"(number), "b"(a), "c"(b), "d"(c) : "memory", "cc");
    return result;
}

static int write_draws(const struct files_draw *cmd, int count)
{
    for (int i = 0; i < count; i++) {
        int sent;
        do {
            sent = sys(SYS_write, 1, (int)&cmd[i], sizeof(*cmd));
        } while (sent == -EINTR);
        if (sent != sizeof(*cmd))
            return -1;
    }
    return 0;
}

static struct files_draw *emit(int type, int x, int y, int w, int h, unsigned short color)
{
    if (queued >= FILES_DRAW_LIMIT - 1)
        return 0;
    struct files_draw *cmd = &drawing[queued++];
    cmd->type = type;
    cmd->x = x;
    cmd->y = y;
    cmd->w = w;
    cmd->h = h;
    cmd->color = color;
    cmd->text[0] = '\0';
    return cmd;
}

static void rect(int x, int y, int w, int h, unsigned short color)
{
    if (w > 0 && h > 0)
        emit(FILES_RECT, x, y, w, h, color);
}

static void text(int x, int y, int width, const char *label, unsigned short color)
{
    int columns = width / 8;
    if (columns < 1 || y + 16 > browser.height)
        return;
    if (columns >= FILES_TEXT_LIMIT)
        columns = FILES_TEXT_LIMIT - 1;
    struct files_draw *cmd = emit(FILES_TEXT, x, y, columns * 8, 16, color);
    if (!cmd)
        return;
    int i = 0;
    for (; i < columns && label[i]; i++)
        cmd->text[i] = i == columns - 1 && label[i + 1] ? '>' : label[i];
    cmd->text[i] = '\0';
}

static void icon(int x, int y, int type)
{
    if (type >= 0)
        emit(FILES_ICON, x, y, 12, 12, type);
}

static void button(int x, int y, int w, int h, int symbol, const char *label, int pressed)
{
    emit(FILES_BEVEL, x, y, w, h, pressed);
    if (symbol >= 0)
        icon(x + (w - 12) / 2 + pressed, y + (h - 12) / 2 + pressed, symbol);
    if (label)
        text(x + 6, y + (h - 16) / 2, w - 10, label, BLACK);
}

static int tree_width(void)
{
    return view.tree && browser.width >= 320 ? browser.width / 3 : 0;
}

static int limit(int n, int min, int max)
{
    return n < min ? min : n > max ? max : n;
}

int files_view_rows(void)
{
    return limit((browser.height - BODY_TOP - STATUS_H) / ROW_H, 1, MAX_ENTRIES);
}

static int toolbar_width(void)
{
    return limit((browser.width - 4) / TOOL_W, 0, COUNT(toolbar));
}

static void build_tree(void)
{
    browser.tree_count = 0;
    if (!tree_width() || browser.path[0] != '/')
        return;
    browser.tree[browser.tree_count++] = 1;
    for (int i = 2; browser.path[i - 1] && browser.tree_count < (int)browser.visible_rows; i++) {
        if (browser.path[i] == '/' || browser.path[i] == '\0')
            browser.tree[browser.tree_count++] = i;
    }
    if (search.active)
        return;
    for (unsigned int i = 0; i < browser.count && browser.tree_count < (int)browser.visible_rows; i++) {
        if (browser.entries[i].directory)
            browser.tree[browser.tree_count++] = -(int)i - 1;
    }
}

static void tree_line(int row, int y, int width)
{
    int value = browser.tree[row];
    int depth = row < 6 ? row : 6;
    int x = 5 + depth * 7;
    if (row) {
        rect(x - 6, y, 1, ROW_H, SHADOW);
        rect(x - 6, y + 7, 5, 1, SHADOW);
    }
    if (value < 0) {
        icon(x, y + 2, ICON_FOLDER);
        text(x + 17, y, width - x - 18, browser.entries[-value - 1].name, BLACK);
    } else {
        char saved = browser.path[value];
        if (!saved)
            rect(x, y, width - x - 1, ROW_H, TREE_CURRENT);
        icon(x, y + 2, saved ? ICON_FOLDER : ICON_OPEN);
        browser.path[value] = '\0';
        const char *leaf = browser.path;
        for (const char *p = browser.path + 1; *p; p++) {
            if (*p == '/')
                leaf = p + 1;
        }
        if (value > 1 && leaf == browser.path)
            leaf++;
        text(x + 17, y, width - x - 18, leaf, BLACK);
        browser.path[value] = saved;
    }
}

static void decimal(char *out, unsigned int value)
{
    char digits[10];
    int n = 0;
    do {
        digits[n++] = '0' + value % 10;
        value /= 10;
    } while (value);
    while (n)
        *out++ = digits[--n];
    *out = '\0';
}

static void draw_directory(void)
{
    static const char *const top_names[] = { "File", "Edit", "View", "Tools" };
    const int w = browser.width, h = browser.height;
    int tree = tree_width(), right = w - 19;
    int size_x = right - 84;
    int status = h - STATUS_H;
    rect(0, 0, w, h, SILVER);
    for (int i = 0; i < COUNT(top_names); i++) {
        int x = 4 + i * 54;
        int current = (int)view.popup == FILE_POPUP + i;
        if (current)
            rect(x, 1, 52, MENU_H - 2, BLUE);
        text(x + 5, 2, 46, top_names[i], current ? WHITE : BLACK);
    }
    rect(0, MENU_H - 1, w, 1, SHADOW);
    for (int i = 0; i < toolbar_width(); i++)
        button(2 + i * TOOL_W, TOOL_TOP + 1, TOOL_W - 2, TOOL_H - 3, toolbar[i].icon, 0, 0);
    rect(0, ADDRESS_TOP - 1, w, 1, SHADOW);
    text(6, ADDRESS_TOP + 3, 44, "Path:", BLACK);
    emit(FILES_BEVEL, 49, ADDRESS_TOP + 1, w - 54, 21, 1);
    rect(50, ADDRESS_TOP + 2, w - 56, 19, WHITE);
    text(54, ADDRESS_TOP + 3, w - 63, search.active ? "Search results" : browser.path, BLACK);

    if (tree) {
        button(0, HEADERS_TOP, tree, BODY_TOP - HEADERS_TOP, -1, "Folders", 0);
        rect(0, BODY_TOP, tree - 1, status - BODY_TOP, WHITE);
        rect(tree - 1, BODY_TOP, 1, status - BODY_TOP, SHADOW);
    }
    button(tree, HEADERS_TOP, size_x - tree, BODY_TOP - HEADERS_TOP, -1, "Name", 0);
    button(size_x, HEADERS_TOP, right - size_x, BODY_TOP - HEADERS_TOP, -1, "Size", 0);
    rect(tree, BODY_TOP, right - tree, status - BODY_TOP, WHITE);
    build_tree();
    for (unsigned int i = 0; i < browser.visible_rows; i++) {
        int y = BODY_TOP + i * ROW_H;
        if (tree && i < (unsigned int)browser.tree_count)
            tree_line(i, y, tree);
        if (i >= browser.count)
            continue;
        const struct file_entry *entry = &browser.entries[i];
        if (i == browser.selected || entry->marked)
            rect(tree, y, right - tree, ROW_H, i == browser.selected ? BLUE : MARKED);
        unsigned short ink = i == browser.selected ? WHITE : BLACK;
        icon(tree + 5, y + 2, entry->link ? ICON_LINK : entry->directory ? ICON_FOLDER :
             entry->executable ? ICON_PROGRAM : ICON_DOCUMENT);
        text(tree + 22, y, size_x - tree - 24, entry->name, ink);
        if (!entry->directory && !entry->link) {
            char size[11];
            decimal(size, entry->size);
            text(size_x + 4, y, right - size_x - 6, size, ink);
        }
    }
    rect(right, BODY_TOP, w - right, status - BODY_TOP, SHADOW);
    button(right + 1, BODY_TOP, 17, 17, ICON_ARROW_UP, 0, 0);
    button(right + 1, status - 17, 17, 17, ICON_ARROW_DOWN, 0, 0);
    int track = status - BODY_TOP - 34;
    int offset = !browser.page ? 0 : browser.more ? track / 3 : track * 2 / 3;
    button(right + 2, BODY_TOP + 17 + offset, 15, track / 3, -1, 0, 0);
    emit(FILES_BEVEL, 2, status + 1, w - 4, STATUS_H - 3, 1);
    const char *state = browser.message ? browser.message :
        search.truncated && search.active ? "First 128 matches" :
        browser.count ? "Double-click to open. Right-click for actions." : "No entries";
    text(7, status + 2, w - 15, state, BLACK);
}

static int inside(struct box box, int x, int y)
{
    return x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h;
}

static void open_popup(enum popup_kind which, int x, int y)
{
    int height = menus[which].count * POP_ROW + 4;
    view.popup = which;
    view.selected = -1;
    view.menu = (struct box){ limit(x, 0, browser.width - POP_W),
                              limit(y, 0, browser.height - height), POP_W, height };
}

static void draw_popup(void)
{
    struct box box = view.menu;
    emit(FILES_BEVEL, box.x, box.y, box.w, box.h, 0);
    for (int i = 0; i < menus[view.popup].count; i++) {
        const struct menu_item *item = &menus[view.popup].items[i];
        int y = box.y + 2 + i * POP_ROW;
        if (view.selected == i)
            rect(box.x + 2, y, box.w - 4, POP_ROW, BLUE);
        icon(box.x + 6, y + 3, item->icon);
        text(box.x + 24, y + 1, box.w - 29, item->label, view.selected == i ? WHITE : BLACK);
    }
}

static int modal(void)
{
    return browser.operation != BROWSE || browser.preview_open || browser.showing_properties;
}

static struct box modal_bounds(void)
{
    int w = limit(browser.width - 20, 1, 440);
    int h = 112;
    if (browser.operation == EDIT_NEW_FILE || browser.preview_open)
        h = browser.height - 16;
    else if (browser.showing_properties)
        h = limit(browser.height - 12, 1, 210);
    else if (browser.operation == REMOVE || browser.operation == RUN_FILE)
        h = 90;
    return (struct box){ (browser.width - w) / 2, (browser.height - h) / 2, w, h };
}

static void modal_buttons(const char **labels, int *actions, int *count)
{
    *count = 2;
    labels[0] = "OK";
    labels[1] = "Cancel";
    actions[0] = '\r';
    actions[1] = CANCEL;
    if (browser.preview_open) {
        *count = 1;
        labels[0] = "Close";
        actions[0] = '\b';
    } else if (browser.showing_properties) {
        labels[0] = "Writable";
        labels[1] = "Close";
        actions[0] = 'w';
        actions[1] = '\b';
    } else if (browser.operation == EDIT_NEW_FILE) {
        *count = 3;
        labels[0] = "Save";
        labels[1] = "Save As";
        labels[2] = "Cancel";
        actions[0] = SAVE;
        actions[1] = SAVE_AS;
        actions[2] = CANCEL;
    } else if (browser.operation == REMOVE || browser.operation == RUN_FILE) {
        labels[0] = browser.operation == REMOVE ? "Delete" : "Run";
        actions[0] = 'y';
    }
}

static struct box modal_button_box(struct box dialog, int total, int index)
{
    return (struct box){ dialog.x + (dialog.w - total * 82) / 2 + index * 82,
                         dialog.y + dialog.h - 29, 76, 22 };
}

static void edit_field(int x, int y, int w, const char *value, int count)
{
    int columns = (w - 15) / 8;
    int start = count > columns ? count - columns : 0;
    emit(FILES_BEVEL, x, y, w, 24, 1);
    rect(x + 2, y + 2, w - 4, 20, WHITE);
    text(x + 6, y + 3, w - 13, value + start, BLACK);
    rect(x + 6 + (count - start) * 8, y + 4, 1, 15, BLACK);
}

static void preview(struct box dialog)
{
    int area_x = dialog.x + 12, top = dialog.y + 45;
    int width = dialog.w - 24, height = dialog.h - 82;
    int edit = browser.operation == EDIT_NEW_FILE;
    const char *name = edit ? browser.name : browser.title;
    text(area_x, dialog.y + 26, width, name, BLACK);
    emit(FILES_BEVEL, area_x, top, width, height, 1);
    rect(area_x + 2, top + 2, width - 4, height - 4, WHITE);

    int columns = limit((width - 14) / 8, 1, LINE_WIDTH);
    int lines = (height - 8) / 16;
    char line[LINE_WIDTH + 1];
    int index = 0, column = 0, row = 0;
    for (int i = 0; i < browser.preview_length; i++) {
        char ch = browser.preview[i];
        if (ch == '\r')
            continue;
        if (ch == '\n' || column == columns) {
            row++;
            column = 0;
        }
        if (ch != '\n')
            column++;
    }
    int skip = edit && row >= lines ? row - lines + 1 : 0;
    for (row = 0; row < skip + lines && index <= browser.preview_length; row++) {
        column = 0;
        for (; index < browser.preview_length && column < columns; index++) {
            char ch = browser.preview[index];
            if (ch == '\n')
                break;
            if (ch != '\r')
                line[column++] = ch == '\t' ? ' ' : ch;
        }
        line[column] = '\0';
        int y = top + 4 + (row - skip) * 16;
        if (row >= skip)
            text(area_x + 6, y, width - 12, line, BLACK);
        if (index == browser.preview_length) {
            if (edit && row >= skip)
                rect(area_x + 6 + column * 8, y + 1, 1, 14, BLACK);
            break;
        }
        if (browser.preview[index] == '\n')
            index++;
    }
}

static void property_number(int x, int y, int width, const char *label, unsigned int value)
{
    char number[11];
    decimal(number, value);
    text(x, y, 148, label, BLACK);
    text(x + 152, y, width - 152, number, BLACK);
}

static void draw_properties(struct box dialog)
{
    int x = dialog.x + 12, y = dialog.y + 31, width = dialog.w - 24;
    unsigned int mode = browser.properties.st_mode;
    icon(x, y, S_ISDIR(mode) ? ICON_FOLDER : S_ISLNK(mode) ? ICON_LINK : ICON_DOCUMENT);
    text(x + 20, y - 2, width - 20, browser.title, BLACK);
    property_number(x, y + 22, width, "Bytes", (unsigned int)browser.properties.st_size);
    property_number(x, y + 40, width, "Owner ID", browser.properties.st_uid);
    property_number(x, y + 58, width, "Group ID", browser.properties.st_gid);
    char permissions[5];
    for (int i = 0; i < 4; i++)
        permissions[i] = '0' + ((mode >> (9 - i * 3)) & 7);
    permissions[4] = '\0';
    text(x, y + 76, 118, "Permissions", BLACK);
    text(x + 152, y + 76, width - 152, permissions, BLACK);
    property_number(x, y + 94, width, "Modified (epoch)", browser.properties.st_mtime);
    if (dialog.h >= 192)
        text(x, y + 112, width, mode & S_IWUSR ? "Owner can write" : "Read-only for owner", BLACK);
}

static const char *dialog_title(void)
{
    if (browser.showing_properties)
        return "Properties";
    if (browser.preview_open)
        return "Document Preview";
    switch (browser.operation) {
    case NEW_FILE: return "New Text Document";
    case NEW_FOLDER: return "New Folder";
    case NEW_LINK: return "New Shortcut";
    case LINK_TARGET: return "Shortcut Target";
    case RENAME: return "Rename";
    case REMOVE: return "Confirm Delete";
    case RUN_FILE: return "Run Program";
    case EDIT_NEW_FILE: return "Text Document";
    case NAME_DRAFT: return "Save As";
    case GO_TO: return "Go to Folder";
    case COPY_TO: return "Copy To";
    case MOVE_TO: return "Move To";
    case SEARCH_FOR: return "Find Files";
    default: return "File Manager";
    }
}

static void draw_modal(void)
{
    struct box box = modal_bounds();
    emit(FILES_BEVEL, box.x, box.y, box.w, box.h, 0);
    rect(box.x + 2, box.y + 2, box.w - 4, 20, BLUE);
    text(box.x + 7, box.y + 3, box.w - 14, dialog_title(), WHITE);
    if (browser.operation == EDIT_NEW_FILE || browser.preview_open) {
        preview(box);
    } else if (browser.showing_properties) {
        draw_properties(box);
    } else if (browser.operation == REMOVE || browser.operation == RUN_FILE) {
        const char *question = browser.operation == REMOVE ?
            "Delete selected files and folders?" : "Run this program in a terminal?";
        text(box.x + 12, box.y + 34, box.w - 24, question, BLACK);
    } else {
        int path = browser.operation == LINK_TARGET || browser.operation == GO_TO ||
            browser.operation == COPY_TO || browser.operation == MOVE_TO || browser.operation == SEARCH_FOR;
        const char *label = browser.operation == SEARCH_FOR ? "Name pattern (e.g. *.txt):" :
            path ? "Path:" : "Name:";
        text(box.x + 12, box.y + 27, box.w - 24, label, BLACK);
        edit_field(box.x + 12, box.y + 47, box.w - 24, path ? browser.target : browser.name,
                   path ? browser.target_length : browser.name_length);
    }
    const char *labels[3];
    int actions[3], count;
    modal_buttons(labels, actions, &count);
    for (int i = 0; i < count; i++) {
        struct box b = modal_button_box(box, count, i);
        button(b.x, b.y, b.w, b.h, -1, labels[i], 0);
    }
}

int files_view_draw(void)
{
    queued = 0;
    emit(FILES_BEGIN, 0, 0, 0, 0, 0);
    draw_directory();
    if (modal())
        draw_modal();
    else if (view.popup)
        draw_popup();
    drawing[queued++].type = FILES_END;
    return write_draws(drawing, queued);
}

int files_view_run(const char *path)
{
    struct files_draw cmd = { .type = FILES_RUN_TEXT };
    while (*path) {
        int i = 0;
        while (i < FILES_TEXT_LIMIT - 1 && *path)
            cmd.text[i++] = *path++;
        cmd.text[i] = '\0';
        if (write_draws(&cmd, 1) < 0)
            return -1;
    }
    cmd.type = FILES_RUN_END;
    return write_draws(&cmd, 1);
}

static int choose_menu(int index)
{
    if (index < 0 || index >= menus[view.popup].count) {
        view.popup = NO_POPUP;
        return 0;
    }
    int action = menus[view.popup].items[index].action;
    if (action == SHOW_NEW) {
        open_popup(NEW_POPUP, view.menu.x + 28, view.menu.y + index * POP_ROW);
        return 0;
    }
    view.popup = NO_POPUP;
    if (action == TOGGLE_TREE) {
        view.tree = !view.tree;
        return 0;
    }
    return action;
}

static int key_event(int key)
{
    if (key == FILES_ESCAPE_KEY) {
        view.key_sequence = 0;
        if (view.popup) {
            view.popup = NO_POPUP;
            return 0;
        }
        return browser.operation != BROWSE ? CANCEL :
            browser.preview_open || browser.showing_properties || search.active ? '\b' : 0;
    }
    if (key == '\033') {
        view.key_sequence = 1;
        return 0;
    }
    if (view.key_sequence) {
        int state = view.key_sequence;
        view.key_sequence = 0;
        if (state == 1 && key == '[') {
            view.key_sequence = 2;
            return 0;
        }
        if (state == 2 && key >= 'A' && key <= 'D') {
            key = ARROW_UP + key - 'A';
        } else if (state == 2 && (key == '5' || key == '6')) {
            view.key_sequence = key;
            return 0;
        } else if ((state == '5' || state == '6') && key == '~') {
            key = state == '5' ? ARROW_LEFT : ARROW_RIGHT;
        } else if (state != 1) {
            return 0;
        }
    }
    if (view.popup) {
        if (key == '\r' || key == '\n')
            return choose_menu(view.selected < 0 ? 0 : view.selected);
        if (key == ARROW_UP || key == ARROW_DOWN) {
            int count = menus[view.popup].count;
            if (key == ARROW_DOWN)
                view.selected = (view.selected + 1) % count;
            else
                view.selected = view.selected <= 0 ? count - 1 : view.selected - 1;
        }
        return 0;
    }
    return key;
}

static int click_modal(int x, int y)
{
    struct box box = modal_bounds();
    const char *labels[3];
    int actions[3], count;
    modal_buttons(labels, actions, &count);
    for (int i = 0; i < count; i++) {
        if (inside(modal_button_box(box, count, i), x, y))
            return actions[i];
    }
    return 0;
}

static unsigned int click_time(void)
{
    struct timeval tv;
    if (sys(SYS_gettimeofday, (int)&tv, 0, 0) < 0)
        return 0;
    return (unsigned int)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

static int click_list(int x, int y, int right)
{
    int column = tree_width(), row = (y - BODY_TOP) / ROW_H;
    if (x >= browser.width - 19) {
        view.last_row = -1;
        if (right)
            return 0;
        return y < (BODY_TOP + browser.height - STATUS_H) / 2 ? ARROW_LEFT : ARROW_RIGHT;
    }
    if (right) {
        view.last_row = -1;
        if (x >= column && row < (int)browser.count) {
            open_popup(ITEM_POPUP, x, y);
            return CONTEXT_ENTRY + row;
        }
        open_popup(SPACE_POPUP, x, y);
        return 0;
    }
    if (x < column) {
        view.last_row = -1;
        return row < browser.tree_count ? TREE_ENTRY + row : 0;
    }
    if (row >= (int)browser.count) {
        view.last_row = -1;
        return 0;
    }
    unsigned int now = click_time();
    if (now && view.last_row == row && now - view.last_time < 500) {
        view.last_row = -1;
        return CLICK_ENTRY + row;
    }
    view.last_row = row;
    view.last_time = now;
    return SELECT_ENTRY + row;
}

static int click_event(int x, int y, int right)
{
    if (modal())
        return right ? 0 : click_modal(x, y);
    if (view.popup) {
        if (!right && inside(view.menu, x, y) && y >= view.menu.y + 2)
            return choose_menu((y - view.menu.y - 2) / POP_ROW);
        view.popup = NO_POPUP;
        if (!right && y >= MENU_H)
            return 0;
    }
    if (y >= BODY_TOP && y < browser.height - STATUS_H)
        return click_list(x, y, right);
    view.last_row = -1;
    if (right)
        return 0;
    if (y < MENU_H) {
        int menu = (x - 4) / 54;
        if (x >= 4 && menu < 4)
            open_popup(FILE_POPUP + menu, 4 + menu * 54, MENU_H);
    } else if (y < ADDRESS_TOP) {
        int index = (x - 2) / TOOL_W;
        if (x >= 2 && index < toolbar_width()) {
            if (toolbar[index].action == SHOW_NEW)
                open_popup(NEW_POPUP, 2 + index * TOOL_W, ADDRESS_TOP);
            else
                return toolbar[index].action;
        }
    } else if (y < HEADERS_TOP) {
        return TOOL_PATH;
    } else if (y < BODY_TOP && x >= tree_width()) {
        return x >= browser.width - 103 ? TOOL_SIZE_SORT : TOOL_NAME_SORT;
    }
    return 0;
}

int files_view_event(const struct files_event *event)
{
    switch (event->type) {
    case FILES_SIZE:
        browser.width = limit(event->x, 280, 640);
        browser.height = limit(event->y, 144, 420);
        view.popup = NO_POPUP;
        view.last_row = -1;
        return WINDOW_LAYOUT;
    case FILES_KEY:
        view.last_row = -1;
        return key_event(event->value);
    case FILES_CLICK:
        if (event->x < browser.width && event->y < browser.height)
            return click_event(event->x, event->y, event->value);
        break;
    }
    return 0;
}
