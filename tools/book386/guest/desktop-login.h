#ifndef BOOK386_DESKTOP_LOGIN_H
#define BOOK386_DESKTOP_LOGIN_H

#include <fiwix/limits.h>
#include <fiwix/types.h>

struct desktop_account {
    char name[33], home[PATH_MAX], shell[PATH_MAX];
    __uid_t uid;
    __gid_t gid, groups[NGROUPS_MAX];
    int group_count;
};

int book386_login(int display, int mouse,
                  int (*paint)(int, const char *, const char *, const char *),
                  int (*session)(int, int, const struct desktop_account *));

#endif
