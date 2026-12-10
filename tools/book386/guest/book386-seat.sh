#!/bin/sh

case " $(cat /proc/cmdline) " in
    *" book386_desktop "*)
        if grep -q ' devpts ' /proc/mounts &&
            saved_tty=$(stty -g </dev/tty1); then
            restore_tty() {
                stty "$saved_tty" </dev/tty1
            }
            trap 'restore_tty' EXIT
            trap 'exit 1' HUP INT TERM
            if stty raw -echo </dev/tty1 &&
                /usr/sbin/book386-desktop </dev/tty1 >/dev/tty1 2>&1; then
                :
            else
                echo "Book386 desktop unavailable; continuing to login." >/dev/tty1
            fi
            restore_tty
            trap - EXIT HUP INT TERM
        fi
        ;;
esac

exec /sbin/mingetty --noclear tty1
