#include <fiwix/errno.h>
#include <fiwix/fcntl.h>
#include <fiwix/statfs.h>
#include <fiwix/unistd.h>

static int sys(int number, int a, int b, int c)
{
    int result;
    __asm__ volatile("int $0x80" : "=a"(result)
                     : "0"(number), "b"(a), "c"(b), "d"(c) : "memory", "cc");
    return result;
}

static void write_text(const char *text, int length)
{
    while (length) {
        int count = sys(SYS_write, 1, (int)text, length);
        if (count == -EINTR)
            continue;
        if (count <= 0)
            return;
        text += count;
        length -= count;
    }
}

static void say(const char *text)
{
    unsigned int length = 0;
    while (text[length])
        length++;
    write_text(text, length);
}

static int meminfo_value(const char *text, const char *key)
{
    while (*text) {
        const char *field = key;
        const char *value = text;
        while (*field && *field == *value) {
            field++;
            value++;
        }
        if (!*field) {
            while (*value == ' ' || *value == '\t')
                value++;
            if (*value < '0' || *value > '9')
                return -1;
            int number = 0;
            do {
                number = number * 10 + (*value++ - '0');
            } while (*value >= '0' && *value <= '9');
            return number;
        }
        while (*text && *text != '\n')
            text++;
        if (*text)
            text++;
    }
    return -1;
}

static void show_value(const char *label, int value, const char *unit)
{
    say(label);
    if (value < 0) {
        say("unavailable\n");
        return;
    }
    char digits[10];
    int first = sizeof(digits);
    do {
        digits[--first] = '0' + value % 10;
        value /= 10;
    } while (value);
    write_text(digits + first, sizeof(digits) - first);
    say(unit);
    say("\n");
}

static void show_memory(void)
{
    char info[1024];
    unsigned int length = 0;
    int fd = sys(SYS_open, (int)"/proc/meminfo", O_RDONLY, 0);
    if (fd >= 0) {
        while (length < sizeof(info) - 1) {
            int count = sys(SYS_read, fd, (int)(info + length), sizeof(info) - 1 - length);
            if (count == -EINTR)
                continue;
            if (count <= 0)
                break;
            length += count;
        }
        sys(SYS_close, fd, 0, 0);
    }
    info[length] = '\0';

    show_value("RAM total:  ", meminfo_value(info, "MemTotal:"), " KiB");
    show_value("RAM free:   ", meminfo_value(info, "MemFree:"), " KiB");
    show_value("Swap total: ", meminfo_value(info, "SwapTotal:"), " KiB");
    show_value("Swap free:  ", meminfo_value(info, "SwapFree:"), " KiB");
}

static int disk_mib(int blocks, int block_size)
{
    return ((unsigned long long)(unsigned int)blocks * (unsigned int)block_size) >> 20;
}

void entry(void)
{
    struct statfs disk;
    say("System Info\n\n");
    show_memory();
    say("\nRoot filesystem (/)\n");
    if (sys(SYS_statfs, (int)"/", (int)&disk, 0) == 0) {
        show_value("Disk total: ", disk_mib(disk.f_blocks, disk.f_bsize), " MiB");
        show_value("Disk avail: ", disk_mib(disk.f_bavail, disk.f_bsize), " MiB");
    } else {
        say("Disk space unavailable\n");
    }

    say("\nPress Enter to close.\n");
    char input;
    int count;
    do {
        count = sys(SYS_read, 0, (int)&input, 1);
    } while (count == -EINTR || (count == 1 && input != '\n' && input != '\r'));
    sys(SYS_exit, 0, 0, 0);
    for (;;) {}
}
