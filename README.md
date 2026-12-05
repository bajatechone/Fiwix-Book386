# Fiwix-Book386

A lightweight Unix-like operating system project for the Book386 (Book86), based on [Fiwix](https://github.com/mikaku/Fiwix) by Jordi Sanfeliu. The goal is a practical, independently installable system for the original 386SX hardware.

**This branch contains the C8 OSS playback preview, based on C7P.** The published `book386` branch tracks the C7P baseline. This source tree includes the kernel, drivers, selected guest programs and development tools. It uses an existing FiwixOS installation and bootloader. The results below cover the 40 MHz 386SX profile in 86Box.

## C8 OSS playback preview

- Applications can write unsigned 8-bit or signed 16-bit little-endian PCM in mono or stereo at input rates from 8,000 to 48,000 Hz through the OSS playback interface.
- The driver converts input to unsigned 8-bit mono in bounded writes and uses the existing 16 KiB Covox queue. `/dev/mixer` adjusts PCM gain.
- `/dev/dsp1` passed 44.1 kHz stereo playback to the 22.05 kHz DAC path with zero underruns under concurrent integer load. The 8,192 Hz `/dev/dsp` default still underruns when a disk CRC reader and the integer workload run together.

[Build and try the preview](tools/book386/audio/c8-validation/README.md) · [C8 validation and limitations](tools/book386/audio/C8-RESULTS.md)

## Supported hardware and capabilities

Target: 40 MHz 386SX, 16 MiB RAM, IDE CompactFlash, VGA, RTL8019AS Ethernet, Yamaha YMF262-M OPL3, Covox-compatible mono DAC at `0x278`, optional 387SX. See the [manufacturer's hardware information](https://8086cpu.com/lm4/109.html) and [audio board](https://www.8086cpu.com/lm6/112.html).

- **Kernel:** i386 protected-mode Unix-like kernel, processes, filesystems, system calls, serial console, compact memory/process structures and optimized copy/fill paths. Optional user-mode CMPXCHG emulation.
- **Memory:** anonymous demand paging to a marked IDE swap partition, fork/COW and slot tracking, live swap drain, cache-first reclamation and a soft 50% disk-buffer budget. `/proc/swapcheck` audits paging integrity.
- **Networking:** RTL8019AS/NE2000 ISA Ethernet with lwIP, PnP activation and programmed I/O.
- **Floating point:** integrated integer-based x87 software emulation for machines without a coprocessor. Hardware 387SX context isolation and exception handling still need work.
- **FM audio:** native `/dev/opl3` driver, MIDI type 0/1 player, 128-program two-/four-operator FM banks and 47 percussion mappings.
- **Digital audio** uses the native `/dev/covox` driver for unsigned 8-bit mono PCM. The player converts integer WAV input using downmixing and resampling and supports volume, dither, buffering and watchdog recovery. Playback can use the RTC or the optional PIT clock.
- **Diagnostics:** kernel and audio regression utilities, emergency keyboard snapshots/abort, `sysdiag`, memory and paging counters.

## What changed from C7I through C7P

- **Buffered WAV reads.** The player can read input in 16 KiB batches. Eligible IDE reads can request two adjacent sectors with one ATA command.
- **Shorter interruptions during playback.** Compact PIT mode lets the audio timer run during more of disk setup and at the beginning of the primary IDE interrupt. The IDE driver transfers the ready sector, then finishes the request through the kernel's deferred interrupt work.
- **Simpler disk timeouts.** Each sector of an eligible primary IDE pair gets a deadline checked by the normal kernel timer. Missing disk interrupts still go through status recovery, and an explicit command abort can retry a single sector.

The [development changelog](CHANGELOG.md) records how these changes accumulated and covers the earlier kernel, paging and sound milestones.

## Build

On an x86 Linux host (Debian/Ubuntu/Pop!_OS):

```sh
sudo apt install build-essential binutils python3
make -j4
make check
make book386-tests
```

Outputs: `fiwix`, `System.map.gz`, and guest tools under `build/book386-tests/`. The kernel targets i386 and does not require host 32-bit libc. lwIP and SoftFloat sources are bundled. Optional audio capture tools need Python NumPy/SciPy, FFmpeg and PulseAudio utilities.

## Boot and use

Use a copy of an existing FiwixOS installation with a Multiboot v1 loader (e.g. GRUB). Replace its kernel at `/fiwix` or `/boot/fiwix`; preserve its existing root-device and boot options. Copy the guest `bin/` utilities to `/bin` and generated `share/` fixtures into `/usr/share/`. Configure a 386SX/40 MHz, 16 MiB RAM, IDE disk, no FPU for emulator testing. For swap, generate the dedicated scratch disk and attach as primary slave (CHS 134/16/63):

```sh
python3 tools/book386/swapdisk.py create book386-swap.img
```

Run `kerneltest` and `swaptest 16 full` as root; the swap disk must be the marked scratch partition, not a data disk. For x87 test groups and conformance capture see the [x87 guide](tools/book386/x87/conformance/README.md).

For FM sound configure ISA SB16 with Nuked OPL3 in 86Box (FM registers only). For PCM configure the LPT DAC / Covox Speech Thing at `0x278`. Enable the actual Book386 DAC according to its hardware manual. Create nodes if absent:

```sh
mknod /dev/opl3 c 240 0
mknod /dev/covox c 241 0
chmod 600 /dev/opl3 /dev/covox
opltest
midiplay /usr/share/midi/gm-audition.mid
covoxtest 8192
covoxplay -w song.wav
covoxplay -p -r 22050 -w song.wav
covoxplay -p -k -R -r 22050 -w song.wav
```

WAV input accepts 8- or 16-bit integer PCM in mono or stereo. The default output rate is 8192 Hz. `-i` enables restricted IDE read windows with fast RTC or PIT playback, and `-a` extends them to additional ATA polling. Use `-p -k -R` for the compact PIT read path and WAV read-ahead. Rates above 22.05 kHz are experimental. Use your own audio or the project's synthetic fixtures. [Covox setup](tools/book386/audio/COVOX.md) · [FM and MIDI](tools/book386/audio/README.md).

## Status and roadmap

C7P passed the i386 build and host regressions. In 86Box, the concurrent disk CRC matched and the paging test verified every byte of a 16 MiB allocation. The cold 22.05 kHz WAV played all 352,800 samples with zero underruns. Its timing error was **+1.780%** on the emulated clock. Stock 86Box recordings measured **+0.495%** with the WAV cached and **+2.213%** on a cold boot, above the 2% cold target. Physical Book386 validation remains pending.

The native sound devices require root access. OSS access follows device node permissions. The roadmap includes improving OSS playback under mixed load, native 387SX context support, other peripherals, additional audio formats and a standalone installable system.

- [C7P validation report](tools/book386/audio/C7P-RESULTS.md)
- [Audio status and technical validation](tools/book386/audio/AUDIO-STATUS.md)
- [C7I validation report](tools/book386/audio/C7I-RESULTS.md)
- [Upstream README](README.upstream.md)

## License

[MIT](LICENSE), with upstream credits and notices retained. Bundled [Berkeley SoftFloat](softfloat/COPYING.txt) uses BSD 3-Clause; lwIP retains its upstream BSD notices.
