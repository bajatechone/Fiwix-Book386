# Fiwix-Book386

FiwixOS for the Book386: a 40 MHz 386SX with 16 MiB of RAM. Try it in QEMU or 86Box from the same checkout and the same VM disk.

## Project status

The goal is a usable small workstation on the Book386’s 386SX, 16 MiB of
RAM, and no hardware coprocessor. The current development preview adds an
opt-in GD5428 desktop with local-account sign-in, resizable windows,
independent terminals, and a graphical, WinFile-style File Manager.
The [desktop instructions](#try-the-experimental-desktop) show how to try
it without replacing an existing VM disk.

QEMU passed the mouse-driven File Manager workflow, including right-click
menus, copying, searching, and resizing. The pinned 40 MHz 86Box profile
passed a graphical smoke test, including folder creation and Properties.
Both booted to runlevel 3 before graphical sign-in and halted from a root
desktop terminal. See the [validation report](docs/video/book386-gd5428.md#graphical-file-manager).

Work still open includes physical Book386 testing, fuller mouse validation
in 86Box, drag-and-drop transfers, and file associations. The desktop is
experimental; the Standard VGA console remains the default boot option.
See [planned `r1` changes](CHANGELOG.md).

## Build on Linux

On Ubuntu or Debian, install the common dependencies (enable Universe on Ubuntu):

```sh
sudo apt update
sudo apt install git build-essential gcc-multilib python3 e2fsprogs patch lame
git clone --branch book386 https://github.com/bajatechone/Fiwix-Book386.git
cd Fiwix-Book386
```

**QEMU** builds the patched emulator on first launch:

```sh
sudo apt install ninja-build pkg-config python3-venv libglib2.0-dev \
    libpixman-1-dev libslirp-dev libsdl2-dev
make -j"$(nproc)" preview-qemu
```

**86Box** uses the pinned Book386 reference setup:

```sh
make -j"$(nproc)" install-86box  # first time only
make -j"$(nproc)" preview-86box
```

Log in as **`root` / `root`** and run `book386-demo` for WAV, OSS PCM, MIDI, MP3, or a network check. The first launch downloads a verified FiwixOS 3.6 base and creates a 1 GiB disk with networking, players, demo files, and a 64 MiB swapfile that starts automatically.

Both previews present a Realtek RTL8019AS ISA Plug and Play Ethernet card
as `eth0` in FiwixOS. Run `book386-demo net` in the guest to ping the
user-mode network gateway (`10.0.2.2`). In QEMU, pass `QEMU_NET=0` to
disconnect networking or `QEMU_NET=1` to use the older ISA NE2000 model.
See the [standalone emulator options](docs/book386-development.md#standalone-emulator-commands).

### Choose a video mode

Text mode is first in GRUB. The other Book386 entries use the same disk:

| To try | Launch | GRUB entry |
| --- | --- | --- |
| GD5428 in 86Box | `make -j"$(nproc)" preview-86box VIDEO=gd5428` | **GD5428 VBE 640x480x16** |
| GD5428 in QEMU | `make -j"$(nproc)" preview-qemu VIDEO=gd5428` | **GD5428 VBE 640x480x16** |
| Generic QEMU framebuffer | `make -j"$(nproc)" preview-qemu` | **QEMU VESA framebuffer 800x600x32** |

Both GD5428 profiles use the same Cirrus VGA ROM. QEMU is useful for functional checks; use 86Box for Book386 timing. MP3 decoding can run slower than real time on the 386SX. The original FiwixOS entries are still available in GRUB.

### Try the experimental desktop

Use a new VM folder to add the desktop entry without replacing an existing disk:

```sh
make -j"$(nproc)" preview-qemu VIDEO=gd5428 VM_DIR=build/images/native-filemanager-preview
```

Use `preview-86box` with the same arguments to try the same disk in 86Box.
Select **Fiwix-Book386 Experimental Desktop (GD5428)** in GRUB. The desktop
asks for an existing FiwixOS username and password. Type the username
and press **Enter**, then do the same for the password. On an unchanged
[official FiwixOS 3.6 image](https://www.fiwix.org/downloads.html), the
initial account and password are both `root`. The session starts in the
account’s home directory and uses its shell and file permissions. Use
the desktop icons or **Apps** (**F3**) to launch **Terminal**, **System
Info**, or **Files**.
Drag a title bar to move a window, or an edge or corner to resize it.
Click **+** to maximize (**o** to restore its size), **_** to minimize,
or **X** to close. A taskbar button brings a window back. Up to four
windows can be open.
Use the arrow keys and **Enter** to choose, or **Esc** to dismiss the menu.
**F2** opens another shell directly.

Right-click a blank part of the desktop and choose **New → Shortcut**,
**Text Document**, or **Folder**. The objects are stored in `~/Desktop`.
Double-click an icon to open it, or right-click it and choose **Open**.
A shortcut is a Fiwix symbolic link; enter an absolute path or a path
relative to `~/Desktop`.

**Files** opens a graphical **File Manager** window in the signed-in
account’s home folder. Use the **File**, **Edit**, **View**, and **Tools**
menus, or click the toolbar icons. Click a folder in the tree to go there,
double-click an entry to open it, or click the **Path** field to go directly
to a folder. Use the scroll arrows to page through the details list. Narrow
windows show the list alone.

Right-click a file or folder for **Open**, **Cut**, **Copy**, **Paste**,
**Copy To**, **Move To**, **Rename**, **Delete**, and **Properties**.
Right-click blank space for **New**, **Paste**, and **Refresh**. The
editor, confirmation prompts, and properties have clickable buttons.

| Task | Menu or keyboard shortcut |
|---|---|
| Open a path or find by wildcard | **Tools** menu, **G**, **F** |
| Sort or show dotfiles | **View** menu, **S**, **H** |
| Mark multiple items | **Edit → Mark / Unmark**, or **Space** |
| Copy, cut, paste | **Edit** menu, **Ctrl+C**, **Ctrl+X**, **Ctrl+V** |
| Copy or move to a folder by path | **File** menu, **C**, **V** |
| New text file, folder, shortcut, rename, delete | **File** menu, **N**, **M**, **L**, **R**, **D** |
| Properties, toggle owner write access | **File → Properties**, **P** then **W** |
| Save a new text file, cancel a dialog, close Files | **Ctrl+S**, **Esc**, **Q** |

Copy, move and confirmed deletion work on folders and their contents.
Search shows up to 128 matches; folders above 512 entries use disk order.
Plain ASCII files open in a short preview. Files can run a native
executable after confirmation; Windows executables and drive mappings
are outside the Fiwix file manager.

**DOS** opens the experimental DOS monitor in its own window. Put
a bootable 1.44 MiB DOS floppy image at `~/dos.img`. You can also attach
a raw DOS hard disk image at `~/dos-hard.img`. Writes are kept in memory
for the session. Close the window or press **Ctrl+]** while it has focus
to exit. See [DOS monitor
setup and compatibility](docs/book386-development.md#experimental-dos-monitor).

Click a title bar or press **F6** to switch keyboard focus; the focused
title bar is brighter green. Click inside the emulator window to capture
the mouse. Release it with **Ctrl+Alt+G** in QEMU or **Ctrl+Shift+G** in
86Box. The keyboard shortcuts also work
without a PS/2 mouse.

Type `exit` to close a shell or press **Enter** in System Info to close it.
Click **Log out** or press **Ctrl+]** to return to the graphical sign-in
screen. Press **Ctrl+]** at sign-in to continue to the text console.
The greeter starts after runlevel 3 services. In a root terminal, `halt`
uses the normal FiwixOS shutdown sequence.
The terminals support line-oriented programs (`TERM=dumb`). Standard VGA remains
the default, and the GD5428 console is still a separate entry.

### Keep or move your VM

The portable VM folder is **`build/images/preview/`**. It holds `FiwixOS-Book386.raw`, a relative-path `86box.cfg`, and the 86Box BIOS settings. The launchers and emulator builds live in the checkout.

Both preview launchers save changes to that disk. Shut down the guest and close the emulator before switching or copying the folder. The launchers reject a second launch while the disk is in use. Use `QEMU_SNAPSHOT=1` with `preview-qemu` for a session whose writes should be discarded.

To reuse a moved folder from any checkout with the emulator set up, pass its path:

```sh
make -j"$(nproc)" preview-qemu VM_DIR=/path/to/preview
```

Use a new `VM_DIR` to start over. Existing images are never replaced. `make prepare-preview` builds the disk without launching it. `make prepare-image` and `make prepare-image-vbe` are aliases for that same disk builder.

## Develop and test

```sh
make -j"$(nproc)"          # kernel and System.map.gz only
make -j"$(nproc)" check    # instruction-set checks and host tests
make -j"$(nproc)" guest-tests
```

- [Development guide](docs/book386-development.md): standalone emulators, packages, and old images.
- [GD5428 console](docs/video/book386-gd5428.md) · [Audio status](tools/book386/audio/AUDIO-STATUS.md) · [Changelog](CHANGELOG.md)

Physical Book386 boot, networking, and audio still need hardware validation. The project’s first whole-project release is planned as `r1`.

## License

[MIT](LICENSE), with [upstream Fiwix credits](README.upstream.md) and component licenses retained.
