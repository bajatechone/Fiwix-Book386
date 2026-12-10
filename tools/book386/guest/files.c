#include <fiwix/dirent.h>
#include <fiwix/errno.h>
#include <fiwix/fcntl.h>
#include <fiwix/signal.h>
#include <fiwix/stat.h>
#include <fiwix/unistd.h>
#include "desktop-input.h"
#include "files-view.h"

#define SORT_LIMIT 512

struct files_browser browser;
struct files_search search;
static struct file_entry sort_index[SORT_LIMIT];

static struct {
    char paths[MAX_ENTRIES][PATH_MAX];
    int count, cut;
} clipboard;

static char home[PATH_MAX];

static int sys(int number, int a, int b, int c)
{
    int result;
    __asm__ volatile("int $0x80" : "=a"(result)
                     : "0"(number), "b"(a), "c"(b), "d"(c) : "memory", "cc");
    return result;
}

static int read_bytes(int fd, void *buffer, unsigned int size)
{
    int count;
    do {
        count = sys(SYS_read, fd, (int)buffer, size);
    } while (count == -EINTR);
    return count;
}

static int equals(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static int length(const char *text)
{
    int count = 0;
    while (text[count])
        count++;
    return count;
}

static void copy(char *dest, const char *source)
{
    while ((*dest++ = *source++)) {}
}

static const char *entry_path(unsigned int index)
{
    return search.active ? search.paths[browser.page * browser.page_size + index] :
        browser.entries[index].name;
}

static void set_entry(struct file_entry *entry, const char *path)
{
    struct stat64 info;
    int found = sys(SYS_lstat64, (int)path, (int)&info, 0) == 0;
    entry->directory = found && S_ISDIR(info.st_mode);
    entry->link = found && S_ISLNK(info.st_mode);
    entry->executable = found && S_ISREG(info.st_mode) && (info.st_mode & (S_IXUSR | S_IXGRP | S_IXOTH));
    entry->size = found ?
        ((unsigned long long)info.st_size > 0xffffffffU ? 0xffffffffU : (unsigned int)info.st_size) : 0;
    entry->modified = found ? info.st_mtime : 0;
    entry->marked = 0;
    int i = 0;
    while (i < NAME_MAX && path[i]) {
        entry->name[i] = path[i];
        i++;
    }
    entry->name[i] = '\0';
}

static int scan_directory(int sorted, unsigned int skip)
{
    unsigned char data[1024] __attribute__((aligned(4)));
    int fd = sys(SYS_open, (int)".", O_RDONLY | O_DIRECTORY, 0);
    if (fd < 0) {
        browser.message = "Cannot list directory";
        return fd;
    }
    int bytes = 0, indexed = 0;
    while (!browser.more && (bytes = sys(SYS_getdents, fd, (int)data, sizeof(data))) > 0) {
        for (int offset = 0; offset < bytes;) {
            const struct dirent *item = (const struct dirent *)(data + offset);
            offset += item->d_reclen;
            const char *name = item->d_name;
            if (name[0] == '.' && (!name[1] || (name[1] == '.' && !name[2])))
                continue;
            if (name[0] == '.' && !browser.show_hidden)
                continue;
            if (sorted) {
                if (indexed == SORT_LIMIT) {
                    sys(SYS_close, fd, 0, 0);
                    return -E2BIG;
                }
                set_entry(&sort_index[indexed++], name);
                continue;
            }
            if (skip) {
                skip--;
                continue;
            }
            if (browser.count == browser.page_size) {
                browser.more = 1;
                break;
            }
            set_entry(&browser.entries[browser.count], name);
            browser.count++;
        }
    }
    if (!browser.more && bytes < 0)
        browser.message = "Cannot read directory";
    sys(SYS_close, fd, 0, 0);
    return browser.more || bytes >= 0 ? indexed : bytes;
}

static int entry_after(const struct file_entry *a, const struct file_entry *b)
{
    if (a->directory != b->directory)
        return b->directory;
    if (browser.sort == 2 && a->size != b->size)
        return a->size < b->size;
    if (browser.sort == 3 && a->modified != b->modified)
        return a->modified < b->modified;
    const unsigned char *left = (const unsigned char *)a->name;
    const unsigned char *right = (const unsigned char *)b->name;
    while (*left && *left == *right) {
        left++;
        right++;
    }
    return *left > *right;
}

static void list_directory(void)
{
    unsigned int skip = browser.page * browser.page_size;
    browser.count = 0;
    browser.more = 0;
    if (sys(SYS_getcwd, (int)browser.path, sizeof(browser.path), 0) < 0)
        browser.path[0] = '\0';
    if (search.active) {
        while (skip + browser.count < search.count && browser.count < browser.page_size) {
            set_entry(&browser.entries[browser.count], search.paths[skip + browser.count]);
            browser.count++;
        }
        browser.more = skip + browser.count < search.count;
    } else if (!browser.sort) {
        scan_directory(0, skip);
    } else {
        int count = scan_directory(1, 0);
        if (count == -E2BIG) {
            scan_directory(0, skip);
            browser.message = "Large folder: using disk order";
        } else if (count >= 0) {
            for (int gap = count / 2; gap; gap /= 2) {
                for (int i = gap; i < count; i++) {
                    struct file_entry value = sort_index[i];
                    int j = i;
                    for (; j >= gap && entry_after(&sort_index[j - gap], &value); j -= gap)
                        sort_index[j] = sort_index[j - gap];
                    sort_index[j] = value;
                }
            }
            while (skip + browser.count < (unsigned int)count && browser.count < browser.page_size) {
                browser.entries[browser.count] = sort_index[skip + browser.count];
                browser.count++;
            }
            browser.more = skip + browser.count < (unsigned int)count;
        }
    }
}

static void change_directory(const char *path)
{
    if (sys(SYS_chdir, (int)path, 0, 0) < 0) {
        browser.message = "Cannot open directory";
        return;
    }
    search.active = 0;
    browser.page = browser.selected = 0;
    list_directory();
}

static void open_path(const char *name)
{
    struct stat64 info;
    if (sys(SYS_stat64, (int)name, (int)&info, 0) < 0) {
        browser.message = "Cannot inspect entry";
        return;
    }
    if (S_ISDIR(info.st_mode)) {
        change_directory(name);
        return;
    }
    if (!S_ISREG(info.st_mode)) {
        browser.message = "Only folders and plain text";
        return;
    }
    if (info.st_mode & (S_IXUSR | S_IXGRP | S_IXOTH)) {
        copy(browser.target, name);
        browser.operation = RUN_FILE;
        return;
    }
    int fd = sys(SYS_open, (int)name, O_RDONLY | O_NONBLOCK, 0);
    if (fd < 0) {
        browser.message = "Cannot open file";
        return;
    }
    int length = -1;
    if (sys(SYS_fstat64, fd, (int)&info, 0) == 0 && S_ISREG(info.st_mode))
        length = read_bytes(fd, browser.preview, sizeof(browser.preview));
    sys(SYS_close, fd, 0, 0);
    if (length < 0) {
        browser.message = "Cannot read file";
        return;
    }
    for (int i = 0; i < length; i++) {
        unsigned char ch = browser.preview[i];
        if ((ch < ' ' || ch > '~') && ch != '\t' && ch != '\r' && ch != '\n') {
            browser.message = "Not plain ASCII text";
            return;
        }
    }
    browser.preview_length = length;
    browser.preview_open = 1;
    int i = 0;
    while (i < NAME_MAX && name[i]) {
        browser.title[i] = name[i];
        i++;
    }
    browser.title[i] = '\0';
}

static void open_entry(void)
{
    if (browser.selected < browser.count)
        open_path(entry_path(browser.selected));
}

static void properties(void)
{
    if (browser.selected >= browser.count)
        return;
    if (sys(SYS_lstat64, (int)entry_path(browser.selected), (int)&browser.properties, 0) < 0) {
        browser.message = "Cannot inspect entry";
        return;
    }
    copy(browser.title, browser.entries[browser.selected].name);
    browser.showing_properties = 1;
}

static void refresh_listing(void)
{
    list_directory();
    if (!browser.count && browser.page) {
        browser.page--;
        list_directory();
    }
    if (browser.selected >= browser.count)
        browser.selected = browser.count ? browser.count - 1 : 0;
}

static void update_layout(void)
{
    browser.visible_rows = files_view_rows();
    if (browser.operation != BROWSE || browser.preview_open || browser.showing_properties ||
        browser.page_size == browser.visible_rows)
        return;
    unsigned int position = browser.page * browser.page_size + browser.selected;
    browser.page_size = browser.visible_rows;
    browser.page = position / browser.page_size;
    browser.selected = position % browser.page_size;
    refresh_listing();
}

static void finish_operation(int result)
{
    browser.operation = BROWSE;
    if (result < 0)
        browser.message = result == -EEXIST ? "That name already exists" :
            result == -ENOTEMPTY ? "Folder is not empty" : "Operation failed";
    else
        refresh_listing();
}

static int wait_program(int pid)
{
    int state, result;
    do {
        result = sys(SYS_waitpid, pid, (int)&state, 0);
    } while (result == -EINTR || (result == pid && (state & 0xff) == 0x7f));
    return result == pid && state == 0;
}

static void exec_program(const char *path, const char *const *args, int output)
{
    int quiet = sys(SYS_open, (int)"/dev/null", O_RDWR, 0);
    if (quiet >= 0) {
        sys(SYS_dup2, quiet, 0, 0);
        sys(SYS_dup2, quiet, 2, 0);
        sys(SYS_dup2, output >= 0 ? output : quiet, 1, 0);
        sys(SYS_close, quiet, 0, 0);
    }
    if (output >= 0)
        sys(SYS_close, output, 0, 0);
    const char *env[] = { "PATH=/bin:/usr/bin", "LC_ALL=C", 0 };
    sys(SYS_execve, (int)path, (int)args, (int)env);
    sys(SYS_exit, 125, 0, 0);
}

static int run_program(const char *path, const char *const *args)
{
    int pid = sys(SYS_fork, 0, 0, 0);
    if (!pid)
        exec_program(path, args, -1);
    return pid > 0 && wait_program(pid);
}

static int join_path(char *path, const char *directory, const char *name)
{
    int first = length(directory), second = length(name);
    if (first + second + 2 > PATH_MAX)
        return 0;
    copy(path, directory);
    if (first && path[first - 1] != '/')
        path[first++] = '/';
    copy(path + first, name);
    return 1;
}

static int marked_entries(void)
{
    for (unsigned int i = 0; i < browser.count; i++) {
        if (browser.entries[i].marked)
            return 1;
    }
    return 0;
}

static int selected_entry(unsigned int index, int marked)
{
    return marked ? browser.entries[index].marked : index == browser.selected;
}

static void remember_selection(int cut)
{
    if (search.active || !browser.path[0]) {
        browser.message = "Open the source folder first";
        return;
    }
    clipboard.count = 0;
    clipboard.cut = cut;
    int marked = marked_entries();
    for (unsigned int i = 0; i < browser.count; i++) {
        if (selected_entry(i, marked) &&
            join_path(clipboard.paths[clipboard.count], browser.path, browser.entries[i].name))
            clipboard.count++;
    }
    browser.message = clipboard.count ? (cut ? "Cut. Ctrl+V to move here." : "Copied. Ctrl+V to paste here.") :
        "No files selected";
}

static void paste(const char *directory)
{
    if (!clipboard.count) {
        browser.message = "Clipboard is empty";
        return;
    }
    struct stat64 info;
    if (sys(SYS_stat64, (int)directory, (int)&info, 0) < 0 || !S_ISDIR(info.st_mode)) {
        browser.message = "Destination must be a folder";
        return;
    }
    int remaining = 0;
    int failed = 0;
    for (int i = 0; i < clipboard.count; i++) {
        const char *source = clipboard.paths[i];
        const char *base = source;
        for (const char *p = source; *p; p++) {
            if (*p == '/')
                base = p + 1;
        }
        char target[PATH_MAX];
        int ok = 0;
        if (join_path(target, directory, base) &&
            sys(SYS_lstat64, (int)target, (int)&info, 0) == -ENOENT) {
            const char *args[] = { clipboard.cut ? "mv" : "cp", clipboard.cut ? "-nT" : "-anT",
                                   "--", source, target, 0 };
            ok = run_program(clipboard.cut ? "/bin/mv" : "/bin/cp", args);
            if (ok && clipboard.cut)
                ok = sys(SYS_lstat64, (int)source, (int)&info, 0) == -ENOENT;
        }
        if (!ok)
            failed = 1;
        if (clipboard.cut && !ok) {
            if (remaining != i)
                copy(clipboard.paths[remaining], source);
            remaining++;
        }
    }
    if (clipboard.cut)
        clipboard.count = remaining;
    refresh_listing();
    browser.message = failed ? "Some files failed or already exist" : "Transfer complete";
}

static void remove_selection(void)
{
    int marked = marked_entries();
    int failed = 0;
    for (unsigned int i = 0; i < browser.count; i++) {
        if (selected_entry(i, marked)) {
            const char *args[] = { "rm", "-r", "--", browser.entries[i].name, 0 };
            if (!run_program("/bin/rm", args))
                failed = 1;
        }
    }
    finish_operation(0);
    if (failed)
        browser.message = "Could not delete some entries";
}

static void find_files(const char *pattern)
{
    int stream[2];
    if (sys(SYS_pipe, (int)stream, 0, 0) < 0) {
        browser.message = "Cannot start search";
        return;
    }
    int pid = sys(SYS_fork, 0, 0, 0);
    if (!pid) {
        sys(SYS_close, stream[0], 0, 0);
        const char *args[] = { "find", ".", "-iname", pattern, "-print0", 0 };
        exec_program("/bin/find", args, stream[1]);
    }
    sys(SYS_close, stream[1], 0, 0);
    if (pid < 0) {
        sys(SYS_close, stream[0], 0, 0);
        browser.message = "Cannot start search";
        return;
    }
    search.count = search.truncated = 0;
    char data[512];
    int offset = 0, lost = 0, bytes;
    while (!search.truncated && (bytes = read_bytes(stream[0], data, sizeof(data))) > 0) {
        for (int i = 0; i < bytes; i++) {
            if (!data[i]) {
                if (!lost && offset) {
                    search.paths[search.count][offset] = '\0';
                    if (!equals(search.paths[search.count], "."))
                        search.count++;
                }
                offset = 0;
                lost = 0;
                if (search.count == MAX_RESULTS) {
                    search.truncated = 1;
                    break;
                }
            } else if (offset < PATH_MAX - 1) {
                search.paths[search.count][offset++] = data[i];
            } else {
                lost = 1;
            }
        }
    }
    sys(SYS_close, stream[0], 0, 0);
    if (search.truncated)
        sys(SYS_kill, pid, SIGTERM, 0);
    int completed = wait_program(pid);
    search.active = 1;
    browser.page = browser.selected = 0;
    list_directory();
    browser.message = !completed && !search.truncated ? "Search incomplete" :
        search.count ? "Enter: open result   Backspace: close" : "No matching names";
}

static void save_new_file(void)
{
    int fd = sys(SYS_open, (int)browser.name, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0) {
        browser.message = fd == -EEXIST ? "Name in use. Ctrl+R: rename draft" : "Cannot save. Ctrl+R: change name";
        return;
    }
    int used = 0;
    while (used < browser.preview_length) {
        int count = sys(SYS_write, fd, (int)(browser.preview + used), browser.preview_length - used);
        if (count == -EINTR)
            continue;
        if (count <= 0)
            break;
        used += count;
    }
    sys(SYS_close, fd, 0, 0);
    finish_operation(0);
    if (used != browser.preview_length)
        browser.message = "File saved only in part";
    else if (browser.close_on_create)
        browser.done = 1;
}

static int path_operation(void)
{
    return browser.operation == LINK_TARGET || browser.operation == GO_TO ||
        browser.operation == COPY_TO || browser.operation == MOVE_TO || browser.operation == SEARCH_FOR;
}

static void enter_name(void)
{
    if (path_operation()) {
        if (!browser.target[0]) {
            browser.message = "Enter a path or pattern";
            return;
        }
        enum operation choice = browser.operation;
        browser.operation = BROWSE;
        if (choice == LINK_TARGET) {
            int result = sys(SYS_symlink, (int)browser.target, (int)browser.name, 0);
            finish_operation(result);
            if (!result && browser.close_on_create)
                browser.done = 1;
        } else if (choice == GO_TO) {
            change_directory(browser.target);
        } else if (choice == SEARCH_FOR) {
            find_files(browser.target);
        } else {
            paste(browser.target);
        }
        return;
    }

    const char *name = browser.name;
    if (!*name || (name[0] == '.' && (!name[1] || (name[1] == '.' && !name[2])))) {
        browser.message = "Enter a file or folder name";
        return;
    }
    if (browser.operation == NEW_FOLDER) {
        int result = sys(SYS_mkdir, (int)name, 0700, 0);
        finish_operation(result);
        if (!result && browser.close_on_create)
            browser.done = 1;
    } else if (browser.operation == NEW_LINK) {
        browser.operation = LINK_TARGET;
        browser.target_length = 0;
        browser.target[0] = '\0';
    } else if (browser.operation == RENAME) {
        struct stat64 info;
        int result = sys(SYS_lstat64, (int)name, (int)&info, 0);
        if (result == -ENOENT)
            result = sys(SYS_rename, (int)browser.entries[browser.selected].name, (int)name, 0);
        else if (result == 0)
            result = -EEXIST;
        finish_operation(result);
    } else {
        if (browser.operation == NEW_FILE)
            browser.preview_length = 0;
        browser.operation = EDIT_NEW_FILE;
    }
}

static void edit_text(int key)
{
    if (key == SAVE)
        save_new_file();
    else if (key == SAVE_AS)
        browser.operation = NAME_DRAFT;
    else if ((key == '\b' || key == 127) && browser.preview_length)
        browser.preview_length--;
    else if ((key >= ' ' && key <= '~') || key == '\r' || key == '\n') {
        int line = 0, col = 0;
        for (int i = 0; i < browser.preview_length; i++) {
            if (browser.preview[i] == '\n' || col == LINE_WIDTH) {
                line++;
                col = 0;
            }
            if (browser.preview[i] != '\n')
                col++;
        }
        if (browser.preview_length >= (int)sizeof(browser.preview) ||
            line >= (int)browser.visible_rows ||
            (line == (int)browser.visible_rows - 1 && (col == LINE_WIDTH || key == '\r' || key == '\n'))) {
            browser.message = "Text limit reached";
            return;
        }
        browser.preview[browser.preview_length++] = key == '\r' ? '\n' : key;
    }
}

static void operate(int key)
{
    if (key == CANCEL) {
        browser.operation = BROWSE;
        if (browser.close_on_create)
            browser.done = 1;
    } else if (browser.operation == EDIT_NEW_FILE) {
        edit_text(key);
    } else if (browser.operation == REMOVE) {
        if (key == 'y' || key == 'Y')
            remove_selection();
        else if (key == 'n' || key == 'N')
            browser.operation = BROWSE;
    } else if (browser.operation == RUN_FILE) {
        if (key == 'y' || key == 'Y') {
            char path[PATH_MAX];
            int absolute = browser.target[0] == '/';
            if ((absolute || (browser.path[0] && join_path(path, browser.path, browser.target))) &&
                files_view_run(absolute ? browser.target : path) == 0)
                browser.message = "Opened in a terminal";
            else
                browser.message = "Cannot open executable";
            browser.operation = BROWSE;
        } else if (key == 'n' || key == 'N') {
            browser.operation = BROWSE;
        }
    } else if (key == '\r' || key == '\n') {
        enter_name();
    } else {
        int is_path = path_operation();
        int *count = is_path ? &browser.target_length : &browser.name_length;
        char *input = is_path ? browser.target : browser.name;
        int limit = is_path ? PATH_MAX - 1 : NAME_MAX;
        if ((key == '\b' || key == 127) && *count) {
            input[--*count] = '\0';
        } else if (key >= ' ' && key <= '~' && (is_path || key != '/') && *count < limit) {
            input[(*count)++] = key;
            input[*count] = '\0';
        }
    }
}

static void tree_open(int index)
{
    int value = browser.tree[index];
    if (value < 0) {
        open_path(entry_path(-value - 1));
    } else {
        char path[PATH_MAX];
        copy(path, browser.path);
        path[value] = '\0';
        change_directory(path);
    }
}

static void prompt_path(enum operation operation)
{
    browser.operation = operation;
    browser.message = 0;
    browser.target_length = 0;
    browser.target[0] = '\0';
}

static void act(int key)
{
    if (key == WINDOW_LAYOUT) {
        update_layout();
        return;
    }
    browser.message = 0;
    if (browser.operation != BROWSE) {
        operate(key);
    } else if (key == '\b' || key == 127) {
        if (browser.showing_properties) {
            browser.showing_properties = 0;
        } else if (browser.preview_open) {
            browser.preview_open = 0;
        } else if (search.active) {
            search.active = 0;
            browser.page = browser.selected = 0;
            list_directory();
        } else {
            change_directory("..");
        }
    } else if (browser.showing_properties && key == 'w') {
        const char *path = entry_path(browser.selected);
        struct stat64 info;
        if (sys(SYS_lstat64, (int)path, (int)&info, 0) < 0 ||
            (!S_ISREG(info.st_mode) && !S_ISDIR(info.st_mode)) ||
            sys(SYS_chmod, (int)path, (info.st_mode & 07777) ^ S_IWUSR, 0) < 0) {
            browser.message = "Cannot change write permission";
        } else {
            properties();
            browser.message = "Write permission updated";
        }
    } else if (!browser.preview_open && !browser.showing_properties) {
        if (key == ARROW_UP && browser.selected)
            browser.selected--;
        else if (key == ARROW_DOWN && browser.selected + 1 < browser.count)
            browser.selected++;
        else if ((key == ARROW_RIGHT && browser.more) || (key == ARROW_LEFT && browser.page)) {
            browser.page = key == ARROW_RIGHT ? browser.page + 1 : browser.page - 1;
            browser.selected = 0;
            list_directory();
        } else if (key == '\n' || key == '\r') {
            open_entry();
        } else if (key >= CLICK_ENTRY && (unsigned int)(key - CLICK_ENTRY) < browser.count) {
            browser.selected = key - CLICK_ENTRY;
            open_entry();
        } else if (key >= SELECT_ENTRY && (unsigned int)(key - SELECT_ENTRY) < browser.count) {
            browser.selected = key - SELECT_ENTRY;
        } else if (key >= CONTEXT_ENTRY && (unsigned int)(key - CONTEXT_ENTRY) < browser.count) {
            browser.selected = key - CONTEXT_ENTRY;
            if (!browser.entries[browser.selected].marked) {
                for (unsigned int i = 0; i < browser.count; i++)
                    browser.entries[i].marked = 0;
            }
        } else if (key >= TREE_ENTRY && key - TREE_ENTRY < browser.tree_count) {
            tree_open(key - TREE_ENTRY);
        } else if (key == 'g' || key == TOOL_PATH) {
            prompt_path(GO_TO);
        } else if (key == 'f' || key == TOOL_SEARCH) {
            prompt_path(SEARCH_FOR);
        } else if (key == 'p' || key == TOOL_INFO) {
            properties();
        } else if (key == TOOL_REFRESH) {
            refresh_listing();
        } else if (key == TOOL_HOME && home[0]) {
            change_directory(home);
        } else if (!search.active && (key == TOOL_MARK_ALL || key == TOOL_UNMARK)) {
            for (unsigned int i = 0; i < browser.count; i++)
                browser.entries[i].marked = key == TOOL_MARK_ALL;
        } else if (!search.active && (key == 's' || key == 'h' ||
                   (key >= TOOL_NAME_SORT && key <= TOOL_DISK_ORDER))) {
            if (key >= TOOL_NAME_SORT && key <= TOOL_DISK_ORDER)
                browser.sort = (key - TOOL_NAME_SORT + 1) % 4;
            else if (key == 's')
                browser.sort = (browser.sort + 1) % 4;
            else
                browser.show_hidden = !browser.show_hidden;
            browser.page = browser.selected = 0;
            list_directory();
            if (!browser.message) {
                static const char *const orders[] = {
                    "Disk order", "Sorted by name", "Largest first", "Most recent first"
                };
                browser.message = key == 'h' ? (browser.show_hidden ?
                    "Showing hidden files" : "Hiding dotfiles") : orders[browser.sort];
            }
        } else if (key == 'r' && search.active) {
            browser.message = "Open the source folder first";
        } else if (key == 3 || key == CANCEL || key == 'c' || key == 'v' || key == TOOL_COPY || key == TOOL_MOVE) {
            int direct = key == 'c' || key == 'v' || key == TOOL_COPY || key == TOOL_MOVE;
            int cut = key == CANCEL || key == 'v' || key == TOOL_MOVE;
            remember_selection(cut);
            if (direct && !search.active && clipboard.count)
                prompt_path(cut ? MOVE_TO : COPY_TO);
        } else if (key == 22 && !search.active) {
            paste(".");
        } else if (key == 'n' || key == 'm' || key == 'l' || key == TOOL_FILE || key == TOOL_FOLDER) {
            if (search.active) {
                browser.message = "Open the target folder first";
                return;
            }
            browser.operation = key == 'n' || key == TOOL_FILE ? NEW_FILE :
                key == 'l' ? NEW_LINK : NEW_FOLDER;
            browser.name_length = 0;
            browser.name[0] = '\0';
        } else if (browser.selected < browser.count) {
            if (key == ' ' && !search.active)
                browser.entries[browser.selected].marked = !browser.entries[browser.selected].marked;
            if (!search.active && (key == 'd' || key == TOOL_REMOVE))
                browser.operation = REMOVE;
            if (!search.active && (key == 'r' || key == TOOL_RENAME)) {
                browser.operation = RENAME;
                browser.name_length = 0;
                browser.name[0] = '\0';
            }
        }
    }
}

static int enter_desktop(void)
{
    int rc = sys(SYS_mkdir, (int)"Desktop", 0700, 0);
    return (rc == 0 || rc == -EEXIST) && sys(SYS_chdir, (int)"Desktop", 0, 0) == 0;
}

static int list_desktop(void)
{
    if (!enter_desktop())
        return 1;
    browser.page_size = DESKTOP_ITEMS;
    list_directory();
    for (unsigned int i = 0; i < browser.count; i++) {
        struct desktop_item item;
        for (unsigned int n = 0; n < sizeof(item.name); n++)
            item.name[n] = '\0';
        copy(item.name, browser.entries[i].name);
        item.type = browser.entries[i].directory ? 'd' : browser.entries[i].link ? 'l' : 'f';
        if (sys(SYS_write, 1, (int)&item, sizeof(item)) != sizeof(item))
            return 1;
    }
    return 0;
}

static int run(int argc, char **argv)
{
    struct files_event event;
    if (read_bytes(0, &event, sizeof(event)) != sizeof(event) || event.type != FILES_SIZE)
        return 1;
    files_view_event(&event);
    browser.page_size = browser.visible_rows = files_view_rows();
    browser.sort = 1;
    if (sys(SYS_getcwd, (int)home, sizeof(home), 0) < 0)
        home[0] = '\0';
    int on_desktop = argc > 1 && equals(argv[1], "--desktop");
    int ready = !on_desktop || enter_desktop();
    list_directory();
    if (!ready) {
        browser.message = "Cannot open Desktop folder";
    } else if (on_desktop && argc > 2) {
        if (equals(argv[2], "--item") && argc > 3) {
            open_path(argv[3]);
        } else if (equals(argv[2], "--new-file") || equals(argv[2], "--new-folder") ||
                   equals(argv[2], "--new-link")) {
            browser.operation = equals(argv[2], "--new-file") ? NEW_FILE :
                equals(argv[2], "--new-folder") ? NEW_FOLDER : NEW_LINK;
            browser.close_on_create = 1;
        }
    }
    while (files_view_draw() == 0) {
        if (read_bytes(0, &event, sizeof(event)) != sizeof(event))
            break;
        int key = files_view_event(&event);
        if (key == 'q' && browser.operation == BROWSE && !browser.preview_open && !browser.showing_properties)
            break;
        if (key)
            act(key);
        if (browser.done)
            break;
        if (browser.page_size != browser.visible_rows)
            update_layout();
    }
    return 0;
}

void entry(int *stack)
{
    int argc = stack[0];
    char **argv = (char **)(stack + 1);
    int result = argc == 3 && equals(argv[1], "--desktop") && equals(argv[2], "--list") ?
        list_desktop() : argc >= 2 && equals(argv[1], "--gui") ? run(argc - 1, argv + 1) : 1;
    sys(SYS_exit, result, 0, 0);
    for (;;) {}
}
