#include <fiwix/errno.h>
#include <fiwix/fcntl.h>
#include <fiwix/ioctl.h>
#include <fiwix/signal.h>
#include <fiwix/termios.h>
#include <fiwix/time.h>
#include <fiwix/unistd.h>
#include "desktop-input.h"
#include "desktop-login.h"

#define ACCOUNT_LENGTH 32
#define AUTH_UID 65534U

static int call(int number, int a, int b, int c, int d, int e)
{
    int result;
    __asm__ volatile("int $0x80" : "=a"(result)
                     : "0"(number), "b"(a), "c"(b), "d"(c), "S"(d), "D"(e) : "memory", "cc");
    return result;
}

static int sys(int number, int a, int b, int c)
{
    return call(number, a, b, c, 0, 0);
}

static void close_fd(int fd)
{
    if (fd >= 0)
        sys(SYS_close, fd, 0, 0);
}

static char *decimal(char *out, unsigned int value)
{
    char digits[10];
    int n = 0;
    do {
        digits[n++] = '0' + value % 10;
        value /= 10;
    } while (value);
    while (n)
        *out++ = digits[--n];
    return out;
}

static int byte_read(int fd, unsigned char *byte)
{
    int result;
    do {
        result = sys(SYS_read, fd, (int)byte, 1);
    } while (result == -EINTR);
    return result;
}

static int same_name(const char *record, const char *name)
{
    while (*name && *record == *name) {
        record++;
        name++;
    }
    return !*name && !*record;
}

struct records {
    int fd, pos, count;
    char data[512];
};

static int read_record(struct records *reader, char *line, int size)
{
    int used = 0;
    for (;;) {
        if (reader->pos == reader->count) {
            int count = sys(SYS_read, reader->fd, (int)reader->data, sizeof(reader->data));
            if (count == -EINTR)
                continue;
            if (count < 0)
                return -1;
            if (!count) {
                if (!used)
                    return 0;
                break;
            }
            reader->pos = 0;
            reader->count = count;
        }
        char ch = reader->data[reader->pos++];
        if (ch == '\n')
            break;
        if (used < size - 1)
            line[used++] = ch;
        else {
            /* Discard the overlong line instead of using a partial record. */
            while (ch != '\n') {
                if (reader->pos == reader->count) {
                    int count = sys(SYS_read, reader->fd, (int)reader->data, sizeof(reader->data));
                    if (count == -EINTR)
                        continue;
                    if (count <= 0)
                        return count ? -1 : 0;
                    reader->pos = 0;
                    reader->count = count;
                }
                ch = reader->data[reader->pos++];
            }
            used = 0;
        }
    }
    line[used] = '\0';
    return 1;
}

static int split_fields(char *line, char **fields, int count)
{
    fields[0] = line;
    for (int i = 1; i < count; i++) {
        while (*line && *line != ':')
            line++;
        if (!*line)
            return 0;
        *line++ = '\0';
        fields[i] = line;
    }
    return 1;
}

static int numeric_id(const char *text)
{
    unsigned int value = 0;
    const char *start = text;
    while (*text >= '0' && *text <= '9' && value <= 65535U)
        value = value * 10 + (*text++ - '0');
    return text != start && !*text && value <= 65535U ? (int)value : -1;
}

static int copy_value(char *dest, int capacity, const char *src)
{
    for (int i = 0; i < capacity; i++) {
        dest[i] = src[i];
        if (!src[i])
            return 1;
    }
    return 0;
}

static int lookup_account(const char *name, struct desktop_account *account)
{
    struct records reader = { .fd = sys(SYS_open, (int)"/etc/passwd", O_RDONLY, 0) };
    if (reader.fd < 0)
        return 0;
    char line[PATH_MAX * 2 + 256], *fields[7];
    int allowed = 0;
    while (read_record(&reader, line, sizeof(line)) > 0) {
        if (!split_fields(line, fields, 7) || !same_name(fields[0], name))
            continue;
        int uid = numeric_id(fields[2]), gid = numeric_id(fields[3]);
        const char *shell = fields[6][0] ? fields[6] : "/bin/sh";
        /* The native su caller may never also be the requested account. */
        if (uid >= 0 && (unsigned int)uid < AUTH_UID && gid >= 0 &&
            fields[5][0] == '/' && shell[0] == '/' &&
            copy_value(account->name, sizeof(account->name), name) &&
            copy_value(account->home, sizeof(account->home), fields[5]) &&
            copy_value(account->shell, sizeof(account->shell), shell)) {
            account->uid = uid;
            account->gid = gid;
            allowed = 1;
        }
        break;
    }
    close_fd(reader.fd);
    return allowed;
}

static int load_groups(struct desktop_account *account)
{
    struct records reader = { .fd = sys(SYS_open, (int)"/etc/group", O_RDONLY, 0) };
    if (reader.fd < 0)
        return 0;
    char line[2048], *fields[4];
    int result;
    account->groups[0] = account->gid;
    account->group_count = 1;
    while ((result = read_record(&reader, line, sizeof(line))) > 0) {
        if (!split_fields(line, fields, 4))
            continue;
        int gid = numeric_id(fields[2]);
        if (gid < 0 || gid == account->gid)
            continue;
        char *member = fields[3];
        while (*member) {
            char *end = member;
            while (*end && *end != ',')
                end++;
            int more = *end != 0;
            *end = '\0';
            if (same_name(member, account->name)) {
                if (account->group_count == NGROUPS_MAX) {
                    close_fd(reader.fd);
                    return 0;
                }
                account->groups[account->group_count++] = gid;
                break;
            }
            if (!more)
                break;
            member = end + 1;
        }
    }
    close_fd(reader.fd);
    return result == 0;
}

static int open_login_slave(int master)
{
    unsigned int number;
    int unlock = 0;
    char path[32] = "/dev/pts/";
    if (sys(SYS_ioctl, master, TIOCGPTN, (int)&number) < 0 ||
        sys(SYS_ioctl, master, TIOCSPTLCK, (int)&unlock) < 0)
        return -1;
    *decimal(path + 9, number) = '\0';
    return sys(SYS_open, (int)path, O_RDWR | O_NOCTTY, 0);
}

static void start_auth(const char *name, int slave)
{
    const char *env[] = { "PATH=/bin:/usr/bin", "TERM=dumb", 0 };
    struct termios mode;
    __gid_t unused_group = 0;

    if (sys(SYS_setsid, 0, 0, 0) >= 0 && sys(SYS_ioctl, slave, TIOCSCTTY, 0) >= 0 &&
        sys(SYS_ioctl, slave, TCGETS, (int)&mode) >= 0) {
        mode.c_lflag &= ~(ECHO | ECHONL);
        mode.c_iflag = (mode.c_iflag & ~(IGNCR | INLCR)) | ICRNL;
        if (sys(SYS_ioctl, slave, TCSETS, (int)&mode) >= 0 &&
            sys(SYS_dup2, slave, 0, 0) >= 0 &&
            sys(SYS_dup2, slave, 1, 0) >= 0 &&
            sys(SYS_dup2, slave, 2, 0) >= 0) {
            close_fd(slave);
            if (sys(SYS_setgroups, 0, (int)&unused_group, 0) >= 0 &&
                sys(SYS_setgid, AUTH_UID, 0, 0) >= 0 &&
                sys(SYS_setuid, AUTH_UID, 0, 0) >= 0) {
                const char *args[] = { "su", "--command", "exit 0", "--", name, 0 };
                sys(SYS_execve, (int)"/bin/su", (int)args, (int)env);
            }
        }
    }
    sys(SYS_exit, 125, 0, 0);
}

static int session_wait(int pid)
{
    int status, result;
    do {
        result = sys(SYS_waitpid, pid, (int)&status, 0);
    } while (result == -EINTR || (result == pid && (status & 0xff) == 0x7f));
    return result == pid && status == 0;
}

static int authenticate(int display, int mouse, const char *name,
                        int (*paint)(int, const char *, const char *, const char *))
{
    int master = sys(SYS_open, (int)"/dev/ptmx", O_RDWR | O_NOCTTY, 0);
    int slave = master < 0 ? -1 : open_login_slave(master);
    int result = 0;

    if (slave >= 0) {
        int pid = sys(SYS_fork, 0, 0, 0);
        if (pid == 0) {
            close_fd(master);
            close_fd(display);
            close_fd(mouse);
            start_auth(name, slave);
        }
        close_fd(slave);
        slave = -1;
        if (pid > 0) {
            int prompted = 0;
            if (paint(display, name, "Checking account...", "Ctrl+]: cancel") < 0)
                result = -1;
            while (!result) {
                fd_set read = { { 0 } };
                __FD_SET(master, &read);
                __FD_SET(0, &read);
                int selected = call(SYS_select, master + 1, (int)&read, 0, 0, 0);
                if (selected == -EINTR)
                    continue;
                if (selected < 0)
                    break;
                unsigned char byte;
                if (__FD_ISSET(master, &read)) {
                    char discard[96];
                    int bytes = sys(SYS_read, master, (int)discard, sizeof(discard));
                    if (bytes <= 0 && bytes != -EINTR)
                        break;
                    if (bytes > 0 && !prompted) {
                        prompted = 1;
                        if (paint(display, name, "Password (hidden):", "Enter: sign in    Ctrl+]: cancel") < 0)
                            result = -1;
                    }
                }
                if (__FD_ISSET(0, &read)) {
                    if (byte_read(0, &byte) != 1 || byte == DESKTOP_EVENT) {
                        result = 2;
                        break;
                    }
                    if (prompted && sys(SYS_write, master, (int)&byte, 1) != 1)
                        break;
                }
            }
            if (result) {
                sys(SYS_kill, -pid, SIGKILL, 0);
                sys(SYS_kill, pid, SIGKILL, 0);
            }
            int passed = session_wait(pid);
            if (!result)
                result = passed;
        }
    }
    close_fd(slave);
    close_fd(master);
    return result;
}

int book386_login(int display, int mouse,
                  int (*paint)(int, const char *, const char *, const char *),
                  int (*session)(int, int, const struct desktop_account *))
{
    const char *message = "Enter: continue    Ctrl+]: text console";
    for (;;) {
        char name[ACCOUNT_LENGTH + 1] = "";
        int len = 0;
        for (;;) {
            if (paint(display, name, "Account:", message) < 0)
                return 1;
            unsigned char key;
            int count = byte_read(0, &key);
            if (count != 1 || key == DESKTOP_EVENT)
                return count < 0;
            if ((key == '\r' || key == '\n') && len)
                break;
            if ((key == 8 || key == 127) && len)
                name[--len] = '\0';
            else if (len < ACCOUNT_LENGTH && ((key >= 'a' && key <= 'z') ||
                     (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9') ||
                     key == '_' || key == '-' || key == '.')) {
                name[len++] = key;
                name[len] = '\0';
            }
        }
        struct desktop_account account;
        int result = name[0] != '-' && lookup_account(name, &account) ?
            authenticate(display, mouse, name, paint) : 0;
        if (result < 0)
            return 1;
        if (result == 1) {
            __uid_t uid = account.uid;
            if (lookup_account(name, &account) && account.uid == uid && load_groups(&account)) {
                message = session(display, mouse, &account) == 0 ?
                    "Signed out. Enter an account." : "Session closed with an error.";
            } else {
                message = "Account changed or groups unavailable.";
            }
        } else {
            message = result == 2 ? "Sign-in canceled." : "Sign-in failed. Try again.";
        }
    }
}
