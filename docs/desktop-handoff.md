# Book386 desktop handoff — December 10, 2026

## Resume here

- Work on branch `book386`. Commit `93ede4b` is the earlier desktop and
  graphical File Manager checkpoint. The DOS checkpoint includes this handoff.
- Latest local gameplay disk: `build/images/dos-performance/postquit-desktop.raw`.
  See [DOS launch and validation](#dos-launch-and-validation) below. The older
  `build/images/native-filemanager-preview/FiwixOS-Book386.raw` disk is useful
  for reproducing the File Manager tests independently.
- Build into a new `VM_DIR` when changing guest files; the preview builder
  deliberately preserves existing disks.

## What the user wants

A 1990s desktop with a real WinFile-style graphical File Manager: clickable
menus and toolbar icons, folder tree and details list, right-click actions,
and dialogs. The previous text-based Files pane was explicitly rejected.
Keep the desktop’s Windows 95–style **New** context menu, movable/resizable
windows, graphical guest-account sign-in, and independent shells.

## Working now

- **Files** opens a native graphical window with **File / Edit / View /
  Tools** menus, a bitmap toolbar, folder tree, details list, editable path
  field via a dialog, and paging arrows. Double-click opens entries; right-click
  opens actions for an entry or **New / Paste / Refresh** on blank space.
  Narrow windows show the details list alone.
- The existing Files operations are available through these controls: create
  text documents, folders and symbolic shortcuts; preview ASCII documents;
  mark items, cut/copy/paste, copy/move to a path, rename, confirmed recursive
  delete, sort, wildcard search, and view properties or toggle owner write
  access. The desktop’s **New** menu also opens the graphical editor. Desktop
  objects live in the signed-in account’s `~/Desktop`.
- The greeter uses the guest’s native credentials. Apps use that account’s
  UID, groups, home and permissions. The desktop starts from the `tty1` service
  after runlevel 3; root’s desktop `PATH` includes `/sbin` and `/usr/sbin`.
  `halt` works. **Log out** returns to the greeter; **Ctrl+]** there goes to
  the text login. GRUB still defaults to Standard VGA.
- This is the Book386 graphical desktop, not an exact Windows binary or
  feature clone. Windows drive/network mappings, per-type associations, and
  drag-and-drop transfers are still missing. Existing text files open in a
  read-only preview; the built-in editor saves new short ASCII documents.
  Search displays up to 128 matches, and directories above 512 entries fall
  back to disk order.

## Implementation map

| Area | Files |
|---|---|
| Desktop compositor, windows, mouse, and app launch | `tools/book386/guest/desktop-demo.c` |
| File Manager drawing and input protocol; compositor renderer | `tools/book386/guest/files-graphics.h`, `desktop-files.h`, `desktop-files.c` |
| File operations and graphical widgets | `tools/book386/guest/files.c`, `files-view.h`, `files-view.c` |
| Native sign-in and seat startup | `tools/book386/guest/desktop-login.c`, `desktop-login.h`, `book386-seat.sh`; installed by `tools/book386/guest_image.py` |
| DOS CPU entry, traps, and scheduling | `kernel/vm86.c`, `kernel/core386.S`, `include/fiwix/vm86.h` |
| DOS monitor, DPMI, audio and graphics | `tools/book386/guest/dos-monitor.c`, `dos-dpmi.c`, `dos-audio.c`, `dos-vga.c`, `desktop-dos.c` |
| Build, launch, and validation notes | `README.md`, `CHANGELOG.md`, `docs/video/book386-gd5428.md`, `docs/book386-development.md` |

Terminal and System Info use PTYs. File Manager runs under the signed-in user
and uses private pipes for pixel-relative input and bounded drawing commands.
Keep display, mouse, and seat descriptors in the compositor. It renders only
completed File Manager frames and clips them to the client area. Draw packets
are 64 bytes; the compositor drains up to one `PIPE_BUF` per read. The DOS
checkpoint also fixes pipe wraparound and atomic writes.

## Validation and launch

- `make -j"$(nproc)" check` and `git diff --check` passed. Both guest binaries
  were built freestanding for `-m32 -march=i386` with no unresolved symbols.
- QEMU passed mouse-driven menu, toolbar and right-click tests, folder-tree
  navigation, double-click preview, document creation/save, properties, copy,
  rename, confirmed delete, wildcard search and resize. A separate test used
  **Desktop → New → Text Document**, then opened the new desktop icon.
- The pinned 40 MHz 386SX / 16 MiB 86Box profile rendered the graphical UI,
  created a folder and opened Properties. Full synthetic mouse coverage on
  86Box is not established; earlier Xvfb pointer-capture tests stalled. QEMU
  and 86Box both verified runlevel 3 before sign-in, cron/atd, and `halt`.
- The last QEMU snapshot session was closed. To try the saved disk again:

  ```sh
  make -j"$(nproc)" preview-qemu VIDEO=gd5428 \
    VM_DIR=build/images/native-filemanager-preview QEMU_SNAPSHOT=1
  ```

  Choose **Fiwix-Book386 Experimental Desktop (GD5428)**, sign in, and click
  **Files**. Omit `QEMU_SNAPSHOT=1` to keep guest changes.
- Host-local QA helpers, if they are still present: the QEMU harness
  `/tmp/opencode/book386-terminal-test.py` has `graphical-files` and
  `graphical-desktop` modes and reads `BOOK386_TEST_DISK`.
  `BOOK386_TEST_FILES_GUI=1 bash /tmp/opencode/book386-check-86box-seat.sh build/images/native-filemanager-preview`
  runs the 86Box graphical smoke test against a disposable copy.
  The latest check log is `/tmp/opencode/book386-graphical-files-check.log`.
   Temporary files are not needed to build or run the preview.

## DOS launch and validation

On a fresh checkout, build with `make -j"$(nproc)" all guest-tests package-dos`
and use [the DOS setup instructions](book386-development.md#experimental-dos-monitor).
The DOS package is built into `build/packages/`; FreeDOS and game media
are supplied separately.

The host-local `build/images/dos-performance/postquit-desktop.raw` disk has
the latest tested FastDoom configuration. It selects the GD5428 desktop
in GRUB. Sign in to the disposable guest as `root` / `root` and open **DOS**
to start E1M1 with sound effects and MIDI. Use the arrow keys, **F** to
fire, **Esc** for the game menu, and **F6** to switch desktop focus.

The following invocation matches the tested 486 QEMU setup and uses the
normal wall clock; the standard Covox launcher uses instruction counting
to validate audio timing.

```bash
qemu=build/emulators/qemu/install
disk=build/images/dos-performance/postquit-desktop.raw
SDL_VIDEODRIVER=x11 "$qemu/bin/qemu-system-i386" -L "$qemu/share/qemu" \
  -machine isapc -accel tcg -cpu 486,fpu=off,vme=off,pse=off -m 16 \
  -vga none -device isa-cirrus-vga,book386-gd5428=on,vgamem_mb=2 \
  -netdev user,id=booknet -device rtl8019as,netdev=booknet \
  -display sdl -snapshot -drive "file=$disk,format=raw,if=ide,index=0" -boot c \
  -audiodev sdl,id=bookaudio -parallel none \
  -device book386-opl3,audiodev=bookaudio -device book386-covox,audiodev=bookaudio
```

Run `make build-qemu` to build the launcher binary. On the original host
the custom QEMU build also uses
`LD_LIBRARY_PATH=/tmp/opencode/book386-gui-deps/usr/lib/x86_64-linux-gnu`.
The run uses an ephemeral disk overlay. Close the emulator before staging
any changes to the base disk.

- Older local comparison disks: `dos-performance/pio-retry.raw` has the
  ATA fix, `dos-performance/fast-trap.raw` adds protected-mode trap batching
  over `dos-performance/keys-audio.raw`, and `dos-performance/responsive.raw`
  was the initial tuned preview with music disabled. These are under
  `build/images/`, as is `dos-realdoom.quI0fl/FiwixOS-Book386.raw`, the last
  tested RealDOOM gameplay disk.
- The QEMU SDL quit test clicked the existing Terminal after FastDoom
  returned to `C:\>`, ran a shell command, opened and dismissed F3 Apps,
  and ran another command. The old launcher closed `/dev/tty1` between
  `stty raw` and desktop startup, causing Fiwix to reset to line-buffered
  input. The updated launcher holds the console open through restoration
  of its original settings. DOS window close, native Files, logout,
  greeter-to-text fallback, and the standard VGA login were also checked.
- Earlier QEMU checks passed: repeated Right releases, host window focus
  loss, terminal input after a DOS focus switch and normal game quit,
  one-shot disk error recovery with a direct DOS BIOS read, and sustained
  gameplay with Sound Blaster and MIDI. The E1M1 slime and exit-imp tests
  did not reproduce the reported long fight slowdown. Local audio captures
  are under `build/images/dos-performance/audio/`.
- The pinned 40 MHz 386SX 86Box profile reached the FreeDOS prompt and ran
  `VER`. A FastDoom retest with the desktop keyboard fix reached renderer
  initialization but did not draw a gameplay frame within five minutes.
  FastDoom audio there remains unverified. Upstream DOSEMU/DOSEMU2 remains
  unported, and physical Book386 validation is pending.
