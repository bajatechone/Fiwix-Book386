#!/bin/sh

run_desktop() (
    # Fiwix resets termios on the last close. Keep tty1 open from
    # stty through the desktop session and restoration of its settings.
    exec </dev/tty1 >/dev/tty1 2>&1
    saved_tty=$(stty -g) || exit 1
    trap 'stty "$saved_tty"' EXIT
    trap 'exit 1' HUP INT TERM
    stty raw -echo && /usr/sbin/book386-desktop
)

case " $(cat /proc/cmdline) " in
    *" book386_desktop "*)
        if grep -q ' devpts ' /proc/mounts && ! run_desktop; then
            echo "Book386 desktop unavailable; continuing to login." >/dev/tty1
        fi
        ;;
esac

exec /sbin/mingetty --noclear tty1
