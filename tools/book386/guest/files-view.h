#ifndef BOOK386_FILES_VIEW_H
#define BOOK386_FILES_VIEW_H

#include <fiwix/limits.h>
#include <fiwix/types.h>
#include <fiwix/stat.h>
#include "files-graphics.h"

#define MAX_ENTRIES 29
#define MAX_RESULTS 128
#define LINE_WIDTH 34
#define CANCEL 24  /* Ctrl+X in a dialog */
#define SAVE 19    /* Ctrl+S */
#define SAVE_AS 18 /* Ctrl+R in the editor */

enum operation { BROWSE, NEW_FILE, NEW_FOLDER, NEW_LINK, LINK_TARGET,
                 RENAME, REMOVE, EDIT_NEW_FILE, NAME_DRAFT, GO_TO,
                 COPY_TO, MOVE_TO, SEARCH_FOR, RUN_FILE };

enum key_action {
    CLICK_ENTRY = 256, SELECT_ENTRY = 320, TREE_ENTRY = 384, CONTEXT_ENTRY = 448,
    TOOL_FILE = 512, TOOL_FOLDER, TOOL_RENAME, TOOL_REMOVE,
    TOOL_COPY, TOOL_MOVE, TOOL_INFO, TOOL_SEARCH, TOOL_PATH,
    ARROW_UP, ARROW_DOWN, ARROW_RIGHT, ARROW_LEFT, WINDOW_LAYOUT,
    TOOL_REFRESH, TOOL_HOME, TOOL_UNMARK, TOOL_MARK_ALL,
    TOOL_NAME_SORT, TOOL_SIZE_SORT, TOOL_DATE_SORT, TOOL_DISK_ORDER
};

struct file_entry {
    char name[NAME_MAX + 1];
    int directory, link, executable, marked;
    unsigned int size, modified;
};

struct files_browser {
    struct file_entry entries[MAX_ENTRIES];
    char path[PATH_MAX], preview[1024], name[NAME_MAX + 1];
    char target[PATH_MAX], title[NAME_MAX + 1];
    struct stat64 properties;
    int tree[MAX_ENTRIES];
    const char *message;
    unsigned int page, count, selected, page_size, visible_rows;
    int more, preview_length, preview_open, close_on_create, done;
    int showing_properties, width, height;
    enum operation operation;
    int name_length, target_length, tree_count, sort, show_hidden;
};

struct files_search {
    char paths[MAX_RESULTS][PATH_MAX];
    unsigned int count;
    int active, truncated;
};

extern struct files_browser browser;
extern struct files_search search;

int files_view_rows(void);
int files_view_draw(void);
int files_view_event(const struct files_event *event);
int files_view_run(const char *path);

#endif
