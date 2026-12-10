#ifndef BOOK386_DESKTOP_INPUT_H
#define BOOK386_DESKTOP_INPUT_H

/* Ctrl+] is intercepted by the desktop. */
#define DESKTOP_EVENT 0x1d

#define DESKTOP_ITEMS 12

/* Fixed records sent by Files --desktop --list after dropping privileges. */
struct desktop_item {
    char name[256];
    unsigned char type; /* 'd' folder, 'l' link, 'f' file */
};

#endif
