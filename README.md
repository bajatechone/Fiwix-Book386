# Fiwix-Book386

A lightweight Unix-like operating system project for the Book386 (Book86), based on [Fiwix](https://github.com/mikaku/Fiwix) by Jordi Sanfeliu. The goal is a practical, independently installable system for the original 386SX hardware.

**Development baseline: C7F.** The repository contains the kernel, hardware drivers, selected user-space programs and development tools. It currently requires an existing FiwixOS userland and bootloader; it is not yet a complete standalone distribution. Development is tested in 86Box. Physical Book386 testing is pending.

## Supported hardware and capabilities

Target: 40 MHz 386SX, 16 MiB RAM, IDE CompactFlash, VGA, RTL8019AS Ethernet, Yamaha YMF262-M OPL3, Covox-compatible mono DAC at `0x278`, optional 387SX. See the [manufacturer's hardware information](https://8086cpu.com/lm4/109.html) and [audio board](https://www.8086cpu.com/lm6/112.html).

- **Kernel:** i386 protected-mode Unix-like kernel, processes, filesystems, system calls, serial console, compact memory/process structures and optimized copy/fill paths. Optional user-mode CMPXCHG emulation.
- **Memory:** anonymous demand paging to a marked IDE swap partition, fork/COW and slot tracking, live swap drain, cache-first reclamation and a soft 50% disk-buffer budget. `/proc/swapcheck` audits paging integrity.
- **Networking:** RTL8019AS/NE2000 ISA Ethernet with lwIP, PnP activation and programmed I/O.
- **Floating point:** integrated integer-based x87 software emulation for machines without a coprocessor. Hardware 387SX context isolation and exception handling still need work.
- **FM audio:** native `/dev/opl3` driver, MIDI type 0/1 player, 128-program two-/four-operator FM banks and 47 percussion mappings.
- **Digital audio:** native `/dev/covox`, interrupt-driven unsigned 8-bit mono PCM, RTC and optional PIT clocks, integer WAV downmix/resampling, volume and dither, bounded buffering and watchdog recovery. 8.192 and 22.05 kHz full-song playback completed in 86Box; actual sound timing/fidelity is still being investigated. Optional RTC-only IDE read interrupt windows reduce measured playback timing error under load.
- **Diagnostics:** kernel and audio regression utilities, emergency keyboard snapshots/abort, `sysdiag`, memory and paging counters.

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
```

WAV input is integer PCM, mono/stereo, 8/16-bit; default WAV output is 8192 Hz. `-i` enables experimental RTC read windows. Higher rates above 22.05 kHz are experimental. Private media is not distributed; import your own. See [audio documentation](tools/book386/audio/README.md) and [C7F test guide](tools/book386/audio/c7f-validation/README.md).

## Status and roadmap

The kernel, networking, software FPU, FM MIDI and PCM drivers are implemented. C7F passed the guest regression, endurance and memory-pressure suites. C7G completed the independent timing matrix on the same kernel; C7H is an experimental PIT-window build undergoing validation. Audio fidelity and clock accuracy remain open; the real machine has not yet been tested. Current limitations include root-only sound devices, no OSS `/dev/dsp` or `/dev/mixer`, no native MP3/tracker decoding, and incomplete native 387SX context support. USB and further peripheral support, a lightweight userland and a complete installable system are future work.

- [Development changelog](CHANGELOG.md)
- [Audio status and technical validation](tools/book386/audio/AUDIO-STATUS.md)
- [C7F validation report](tools/book386/audio/C7F-RESULTS.md)
- [Upstream README](README.upstream.md)

## License

[MIT](LICENSE), with upstream credits and notices retained. Bundled [Berkeley SoftFloat](softfloat/COPYING.txt) uses BSD 3-Clause; lwIP retains its upstream BSD notices.
