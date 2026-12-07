# Development changelog

Whole-project revisions, newest first. Detailed benchmark data belongs in the linked validation reports. Test results below are from emulator and host testing.

## Unreleased — planned `r1`

- Establish one revision number for the kernel, tools, and docs.
- The baseline includes OSS PCM playback and mixer controls, root-disk swap, and the optional GD5428 framebuffer console with accelerated scrolling and glyph drawing.
- Add an optional Linux-hosted build of the FiwixOS audio tools package.
- Add an optional boot disk build from the official FiwixOS image, with both the Book386 and upstream kernels available in GRUB.
- Add an optional GD5428 image build that compiles and installs patched GRUB and puts the banked VBE console second in the boot menu.
- Add opt-in QEMU user-mode networking and a kernel probe for its ISA NE2000 at `0x300`. Keep the RTL8019AS as the first choice for physical hardware and 86Box.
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
