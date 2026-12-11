# Development changelog

Whole-project revisions, newest first. Detailed benchmark data belongs in the linked validation reports. Test results below are from emulator and host testing.

## Unreleased — planned `r1`

- Establish one revision number for the kernel, tools, and docs.
- The baseline includes OSS PCM playback and mixer controls, root-disk swap, and the optional GD5428 framebuffer console with accelerated scrolling and glyph drawing.
- Add an optional Linux-hosted build of the FiwixOS audio tools package.
- Add an optional boot disk build from the official FiwixOS image, with both the Book386 and upstream kernels available in GRUB.
- Add an optional GD5428 image build that compiles and installs patched GRUB and puts the banked VBE console second in the boot menu.
- Add opt-in QEMU user-mode networking and a kernel probe for its ISA NE2000 at `0x300`. Keep the RTL8019AS as the first choice for physical hardware and 86Box.
- Add the RTL8019AS ISA Plug and Play card to the local QEMU build and use it by default in QEMU previews. The stock QEMU ISA NE2000 remains selectable.
- Add a Fiwix VM86 monitor interface, a desktop DOS window, and an optional DOS monitor package. QEMU passed FreeDOS, packed VGA, 8-bit Sound Blaster DMA, OPL3, MPU-401 MIDI, EMS, and DPMI smoke tests. RealDOOM and FastDoom completed a 220-tic timedemo excerpt and produced separate music and PCM captures during gameplay. Full game and DOSEMU compatibility remain open.
- Fix nested IRQ entry before a DOS trap has restored kernel data segments. FreeDOS reached its prompt in the DOS window on the pinned 40 MHz 386SX 86Box profile after the fix.
- Batch protected DOS single-step traps in the kernel until the monitor needs to handle a flags instruction. In the QEMU FastDoom movement test with sound effects and music, this eliminated the sampled frame gaps longer than half a second.
- Check ATA status before accepting PIO read data. The DOS monitor retries a backing-image I/O error once. QEMU fault injection verified recovery from one failed read and an error return for a persistent failure.
- Preserve DOS key releases across BIOS polls and focus changes, and clear translated keyboard state when leaving raw input. The local SDL frontend releases held keys when its host window loses focus. The desktop repaints only the 320×200 DOS image on an ordinary graphics update.
- Keep `/dev/tty1` open across desktop startup so Fiwix preserves the console's raw terminal settings. In QEMU SDL, exiting FastDoom and clicking the existing Terminal now leaves shell input and F3 Apps responsive without waiting for Enter.
- Fix a boot stall if an IDE reset, identify command, or transfer-mode setup completes just before the probe waits for its interrupt.
- Retested the prepared FiwixOS 3.6 image in QEMU 10.2.1 and 86Box 7.0 build 11138 (ICOP-6021). Both reached login and received 3 of 3 replies from the SLiRP gateway, using the ISA NE2000 and RTL8019AS respectively.
- Add a local QEMU source build with an optional ISA OPL3 device for FM/MIDI playback.
- Add optional no-coprocessor 386 instruction compatibility and Covox/OSS PCM playback to the local QEMU build.
- Add a separate FiwixOS `.ipk` for mpg123 1.34.0 with i386 fixed-point decoding and a Covox default of 8,192 Hz unsigned 8-bit mono on `/dev/dsp`.
- Make 8,192 Hz unsigned 8-bit mono the default advertised by OSS while retaining format negotiation and conversion. Default host emulator and package builds to all available CPU threads.
- Add ready-to-use 86Box and QEMU previews with configured SLiRP networking, Covox and OPL3, preinstalled players and demos, and VBE boot options.
- The prepared QEMU and 86Box previews received all three SLiRP gateway replies and produced audio in host captures from all four demos. QEMU booted the 800×600 VESA framebuffer. The 86Box GD5428 preview booted at 640×480, passed its scrolling, clearing, and glyph self-tests, and played the WAV demo with zero underruns.
- Add an opt-in GD5428 ISA QEMU preview with the same pinned VGA option ROM as 86Box. Text mode stays first in GRUB, followed by 640×480×16 banked VBE. The QEMU guest passed the GD5428 scroll, clear, and glyph acceleration self-tests, logged in, and reached the SLiRP gateway in VBE mode.
- Every fresh Book386 image includes a fully allocated 64 MiB Fiwix-format swapfile. The guest enables it after the boot-time filesystem checks and disables it before shutdown remounts root read-only.
- Verified file-backed page-out and page-in under memory pressure in the 16 MiB QEMU guest, followed by a clean shutdown and filesystem check.
- Allow static guest programs such as `swapctl` to load when their final ELF segment is read-only and has no BSS tail to clear.
- Consolidate the preview targets into one portable, writable VM disk for QEMU and 86Box. Choose the video card at launch and select its mode in GRUB. The launchers lock the shared disk against concurrent use.
- Verified that guest files persist when moving the preview folder and switching from QEMU to 86Box and back.
- Add an opt-in GD5428 desktop boot entry with a userspace RGB565 window demo. The console is restored when the display descriptor closes, and the demo times out if left unattended.
- In patched QEMU on the 386SX profile, the initial desktop demo drew correctly and reached login after both Enter and the timeout. The Standard VGA and GD5428 console entries also reached login.
- Fix stale GD5428 pixels in QEMU's SDL window by publishing full graphics frames during display refresh. Verified the desktop, the echoed username, and the password prompt in the host window itself.
- Replace the static desktop demo with a keyboard-driven 72×24 PTY terminal. It starts `/bin/sh` as `nobody` and restores the console on `exit` or Ctrl+]. Verified the shell's UID, scrolling with `ls -1 /bin`, and `exit` in both QEMU and 86Box build 11138 (40 MHz 386SX). Also verified Ctrl+] in QEMU while a command was running.
- Add two independent terminal panes. F2 opens the second tile, F6 switches keyboard focus, and closing a shell expands its peer without restarting it. Verified that the second shell could accept commands and scroll while the first was busy on the pinned 86Box profile.
- Add a PS/2 desktop pointer, click-to-focus title bars, and a New Terminal button. Pointer motion repaints only its old and new bounds. Verified mouse launch and focus while the other pane scrolled in QEMU and on the pinned 86Box profile. F2 and F6 still work without a mouse.
- Replace the New Terminal button with an Apps menu. Launch another shell or a System Info pane that shows RAM, swap, and root filesystem space. The menu works with the mouse or F3, and closing System Info leaves the other pane running. See the [GD5428 validation notes](docs/video/book386-gd5428.md#desktop-apps).
- Add a read-only Files app to the Apps menu. Browse guest directories and preview plain ASCII files by mouse or keyboard in a separate pane. See the [GD5428 validation notes](docs/video/book386-gd5428.md#desktop-apps).
- Add a black-and-green desktop with launcher icons, overlapping draggable windows, maximize and minimize controls, and a taskbar. Files starts in a writable home folder and can create text files and folders, rename entries, and delete them after confirmation. See the [workstation validation notes](docs/video/book386-gd5428.md#retro-workstation).
- Add graphical sign-in and logout using the guest’s native account credentials. Desktop apps use the signed-in account’s home, UID, GID and supplementary groups. Resize windows by dragging any edge or corner; Terminal updates its PTY size and Files repaginates.
- Start the desktop from the `tty1` service after runlevel 3 startup and include the system administration directories in root’s shell path. Add the desktop’s **New** context menu and persistent icons, plus a folder tree, sorting, search, properties, multi-selection, and recursive file operations in Files.
- Replace the terminal-based Files view with a graphical File Manager client. It has a menu bar, bitmap icon toolbar, folder tree, details pane, right-click menus, and dialogs. The logged-in user’s Files process exchanges drawing commands and pixel-based input with the desktop through private pipes.
- Verify the graphical File Manager workflow by mouse in QEMU and verify folder creation and Properties on the pinned 40 MHz 86Box profile. See the [desktop validation report](docs/video/book386-gd5428.md#graphical-file-manager).
- Before tagging `r1`, run `make check` and boot the candidate in the standard VGA 86Box setup.

## Milestone history

### C9 — GD5428 banked framebuffer console

- Boot GD5428 banked VBE 1.2 on the 386SX with a rebuilt GRUB stage2. Keep standard VGA as the normal boot choice.
- Use BIOS scanline pitch for console drawing and fix erasing across rows, right-edge deletion, and clearing the exposed text row on scroll.
- Enable on-card scroll copies and clearing with `gd5428_blt` after startup checks. After a timeout, repaint from the text buffer and continue in software.
- Keep the Bochs V20 software glyph experiment opt-in and add Book386 CPU profile reporting. [Graphics setup and results](docs/video/book386-gd5428.md)

### C8 — swap on the main disk

- Fiwix can use a reserved 64 MiB `/swapfile` on the ext2 root partition. It keeps track of the file's disk blocks at activation and uses them directly when it needs to move data out of RAM. The existing swap partition option still works.
- On a one-disk 86Box setup, a 16 MiB test verified every byte after 2,794 page-outs and 1,398 page-ins with zero swap I/O errors. Swapoff restored six live pages. The offline filesystem check passed, and a follow-up boot confirmed clean shutdown.
- File swap starts when the image runs `swapctl on /swapfile` after root becomes writable. Guest shutdown can run `swapctl off /swapfile` before making root read-only. Physical CF timing and playback with file swap remain open.

### C8 — OSS playback on the main branch

- The default 8,192 Hz sound output now keeps up with 44.1 kHz stereo playback in the tested 86Box console. The faster conversion produces identical audio samples.
- Both memory-fed and cold-disk playback delivered all 131,072 samples with zero underruns while a disk read and an integer job ran. [C8 results](tools/book386/audio/C8-RESULTS.md)
- The README explains the current build, how to update a copy of a FiwixOS image, and the intended Book386 hardware setup.

### C8 — first OSS preview

- Add `/dev/dsp` and an optional higher-rate `/dev/dsp1` for OSS PCM playback. Accept 8-bit or 16-bit mono or stereo, then convert to the Covox format using integer arithmetic and the existing playback queue.
- Add `/dev/mixer` PCM gain, bounded writes, and startup buffering. The host tests cover conversion, split frames, queue wrap, and gain.
- The 22.05 kHz path passed the emulator playback test with all 352,800 samples and zero underruns. The first preview's 8,192 Hz output recorded underruns under combined disk and CPU load. Native Covox playback, disk CRC and 16 MiB paging passed. [C8 results](tools/book386/audio/C8-RESULTS.md).

### C7P — fixed deadlines for paired IDE reads

- Give each sector of an eligible primary IDE pair its own one-second deadline, checked by the normal kernel timer. Arming the deadline takes a few state updates and recovery can still pick up a sector that is ready after a missed interrupt.
- The i386 build, host regressions, concurrent disk CRC, and byte-for-byte 16 MiB paging check passed. Stock 86Box measured +0.495% warm and +2.213% cold on the same WAV. [C7P results](tools/book386/audio/C7P-RESULTS.md).

### C7O — earlier audio service during IDE interrupts

- Open the existing PIT audio window earlier for eligible primary IDE paired reads. Keep the interrupt controller's mask bytes in memory to cut register readbacks during mask updates.

### C7N — shorter IDE interrupt work

- Read ATA status and transfer the ready sector in IRQ14. Defer request completion and timeout bookkeeping so the audio timer can run. Release IRQ14 once the next sector has a timeout or the request is complete.

### C7K — WAV read-ahead and compact PIT disk setup

- Add optional 16 KiB WAV input batches with `-R`. Add `-k` for an audio-only PIT window around eligible IDE read setup, and `-D` for optional pending-interrupt diagnostics.

### C7J — paired IDE reads

- Issue two-sector reads when consecutive sectors are already part of an eligible request. Retry with single sectors after an explicit command abort. The sectors still complete individually.

### C7I — functionally validated (86Box)

- Add opt-in expanded ATA select/read polling windows and reduced PIT PIC mask I/O, preserving C7H as the control.
- Add matched live/warm-cache timing trials and installer executable verification. All nine guest trials and the extended suite passed. Independent host timing provisionally met two of three targets. [Results](tools/book386/audio/C7I-RESULTS.md). [Build changes](tools/book386/audio/C7I-CHANGES.md).

### C7H — functionally validated (86Box)

- Extend restricted ATA read-data interrupt windows to optional PIT playback. Defer logical timer processing during the nested leaf IRQ path.
- Add nested IRQ/defer counters, nine-mode timing matrix, concurrent CRC check, endurance and paging regression.
- Host build, mock tests, all nine timing trials and extended guest suite pass. Optimized PIT timing error +2.470% at 8192 and +7.509% at 22050 Hz; targets not yet reached. [Validation](tools/book386/audio/C7H-RESULTS.md). Physical validation pending. [Build notes](tools/book386/audio/C7H-CHANGES.md).

### C7G — validated diagnostic milestone

- Keep the C7F kernel unchanged. Matched raw/live fixtures at 8192 and 22050 Hz, seven playback modes, energy-envelope host timing with isolated capture fallback.
- Host fixture byte comparisons, drift/noise/ambiguity simulations and guest runner guards pass. All seven guest tests and host marker trains completed; timing errors remain. [C7G results](tools/book386/audio/C7G-RESULTS.md). Physical validation pending.
- [C7G changes and test log](tools/book386/audio/c7g-validation/CHANGELOG.md).

### C7F — 2026-12-02

- Add opt-in RTC-only ATA read interrupt windows (`covoxplay -i`), preserving PIC masks and restricting nesting to the fast IRQ8 leaf path.
- Add window/IRQ counters and option guards, synthetic capture fixtures, independent host audio analyzer, endurance/pressure/regression runners.
- Preserve C7E paging policy and default PCM clocks. All four guest phases pass; independent host capture identifies only two of five trains. See [C7F results](tools/book386/audio/C7F-RESULTS.md).

### C7A–C7E

- Fixed-point WAV resampling, mono downmix, volume/dither, optimized integer conversion and fragmented-read correctness.
- Watchdog and cancellation/reopen handling, grouped disk read and locking fixes, live diagnostics and emergency snapshot/abort.
- Cache-first memory reclamation and soft buffer-cache budget; full file verification, genuine swap pressure and full-song 8192 Hz endurance validated. [C7E results](tools/book386/audio/C7E-RESULTS.md).

### C1–C6

Native Covox PCM driver, optimized i386 RTC and PIT interrupt paths, 16 KiB buffering, bounded refill waits, PCM WAV conversion and experimental higher rates.

### A1–A4

Native OPL3, MIDI sequencing, original GM-style two- and four-operator banks and percussion mapping.

### V047 / v0.4.0-pre7

Compact kernel structures, optimized integer operations, shared TSS, I/O permission isolation, anonymous swap and regression tools; RTL8019AS v0.2.0 and software x87 v0.8.0 integration.
