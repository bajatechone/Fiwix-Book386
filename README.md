# Fiwix-Book386

**An open-source operating system project for the Book386 (Book86), starting with the kernel.**

Fiwix-Book386 is an independent, experimental build of Jordi Sanfeliu's
Fiwix kernel, specifically adapted for the
[BOOK386 retro computer](https://8086cpu.com/lm4/109.html).
The long-term goal is to develop a complete, lightweight Unix-like operating
system tailored to this machine, making its original 386-class hardware
useful beyond DOS without requiring a newer processor or more memory.

**Current status: work in progress, not a complete standalone operating
system.** This repository currently contains a modified kernel, hardware
drivers, build tools, regression tests, and selected user-space utilities
for use with an existing FiwixOS installation. It integrates the V047
performance preview (v0.4.0-pre7), RTL8019AS driver v0.2.0, x87 emulation
v0.8.0, OPL3 audio milestones A1–A4, and native Covox PCM milestones C1–C7E.
C7E is the current guest-regression-tested development baseline, including
cache-first reclamation and full 8 kHz playback endurance. Development and
validation have primarily taken place in 86Box; full compatibility with
physical Book386 hardware has not yet been established.

## Target hardware

The BOOK386 is a portable retro PC built around a 40 MHz 386SX processor
with 16 MB of RAM, IDE CompactFlash storage, VGA graphics, a Yamaha YMF262-M
OPL3 synthesizer, an onboard Covox-compatible 8-bit mono PCM DAC, RTL8019AS
Ethernet, and an optional 387SX math coprocessor.

The [manufacturer's audio board documentation](https://www.8086cpu.com/lm6/112.html)
describes the OPL3 interface at I/O port `0x388` and the Covox DAC at
`0x278`. The Covox interface is not a Sound Blaster DSP and requires
CPU-timed sample output. C7E provides native PCM and resampled WAV playback without
requiring a math coprocessor. See [current audio status](tools/book386/audio/AUDIO-STATUS.md).

[Official Book386 product information, specifications and schematics](https://8086cpu.com/lm4/109.html)

## Project direction

The first priority is a stable, efficient kernel that supports the
Book386's hardware and works within its limited CPU and memory resources.
Subsequent development may extend this foundation into an independently
installable system with an integrated userland, networking tools, audio
applications, storage and peripheral support, and lightweight development
and productivity software.

These are development objectives, not claims of completed functionality.
The intention is to build a practical system for the real 386SX rather than
an operating system that merely runs on a modern emulator. Physical hardware
testing, broader driver coverage, and a complete distributable system
remain important milestones.

The fork retains the Git history of [upstream Fiwix](https://github.com/mikaku/Fiwix)
through commit `134618aa06038c1c23cc7335d59a2ebdbed8dc8c`. See the
[upstream README](README.upstream.md) for the original kernel overview.

## Book386 changes

| Area | What the fork adds |
| --- | --- |
| ISA Ethernet | RTL8019AS and NE2000 support through lwIP, including ISA Plug and Play activation, station address and card SRAM checks, and 8-bit and 16-bit programmed I/O transfers. |
| 386 compatibility | Optional user-mode `CMPXCHG` emulation on a 386 for compatible binaries that use that instruction. |
| Floating point | A Berkeley SoftFloat-backed x87 fallback when the machine has no FPU. It covers 80-bit arithmetic, rounding and exception handling, environment save and restore, signal-state snapshots, and selected transcendental operations. A detected hardware coprocessor uses the native path. Native hardware FPU context switching and exception handling still need verification/implementation. The experimental x87-to-integer bridge is disabled by default. |
| RAM and process overhead | Faster copy and fill routines, compact physical-page records, reclaimable buffer descriptor slabs, allocator and page-cache changes, and tighter boot memory reporting. Per-process descriptor and signal data are allocated as needed. A single hardware TSS replaces per-process TSS entries, with I/O permission maps allocated on demand. The default limits are 64 process slots, 256 descriptors per process, and 1,024 system-wide open-file entries. |
| Serial console | Keeps queued output in order with bounded transmit waits, and includes console regression tests. |
| Experimental swap | Demand paging for anonymous memory to a marked IDE scratch partition, with swap-slot reference tracking across fork, copy-on-write, exit, and unmap. Zero-page discard and cross-process eviction at safe points reduce pressure. `/proc/swapcheck` audits live PTEs and slot ownership. C7E prioritizes clean-buffer reclamation before anonymous eviction and prefers buffer reuse above a soft 50% RAM budget. `swapoff` recovers clean buffers when it needs headroom, revalidates mappings around disk I/O, and keeps swap enabled if the remaining pages cannot fit. |
| OPL3 FM audio | Native YMF262 register driver at `0x388–0x38b`, optional hardware detection, root-only exclusive `/dev/opl3` access, register validation and automatic mute on close. User-space MIDI playback with a full 128-program FM bank, 47 percussion mappings, and dynamic two-/four-operator voice allocation. |
| Covox digital audio (C1–C7E) | Native `/dev/covox` at `0x278`, 16 KiB queue, optimized i386 IRQ8 and optional IRQ0 paths, bounded refill waits, integer WAV resampling, watchdog recovery and automated validation. Output is 8-bit mono; 32/44.1 kHz modes are experimental and not recommended for normal use. |

## Build the kernel

Use a Linux x86-64 host with GNU GCC capable of generating `-m32` code, GNU
binutils, GNU Make, Bash, Python 3, and standard tools such as `tar` and `gzip`.
On Debian, Ubuntu, or Pop!_OS, install the build tools if needed.

```sh
sudo apt install build-essential binutils python3
make -j4
make check
make book386-tests
```

The kernel build writes `fiwix` and `System.map.gz` in the source root. The
default build uses i386 instructions and links without host 32-bit C
libraries or `libgcc`. The source tree contains lwIP and SoftFloat, so the
build can run offline. Run `make clean` before rebuilding with a changed
configuration.

`make check` inspects the linked ELF32/i386 kernel and runs the allocator,
paging, swap-slot, swap-probe, x87, OPL3, MIDI and Covox host regressions. The x87 harness links a
host build of SoftFloat using the kernel's 8086 specialization. These tests
exercise kernel code through host fixtures. `make book386-tests` builds the
test commands and the x87 capture tool in `build/book386-tests/bin/` for use
inside FiwixOS.

## Boot and test in 86Box

Use a working FiwixOS installation with a Multiboot v1 loader such as GRUB.
Copy `fiwix` to the existing Multiboot kernel path on a copy of the FiwixOS
boot disk, usually `/fiwix` or `/boot/fiwix`. Keep that installation's root
device and boot settings. The stock two-partition IDE test image uses
`root=/dev/hda2 ro`. The message `mounted root device (ext2 filesystem)`
reports a successful mount. Fiwix then starts `/sbin/init` from the root
filesystem. A FiwixOS installation provides the userland for these tests.

Copy the contents of `build/book386-tests/bin/` into the guest's `/bin`.
For the default kernel configuration, create `/var/tmp/x87-signal-enabled`
and `/var/tmp/x87-trans-enabled` in the guest to enable the corresponding
test groups. Set the FPU to absent in 86Box when testing the software path.
For the optional read-only filesystem check, run the following on a host with
`e2fsprogs` and copy the two generated files into the guest's `/var/tmp`.

```sh
bash tools/book386/make-fsck-fixture.sh x87-fsck.img x87-fsck-reference.txt
```

To exercise swap, create an empty raw test disk with the expected marker.
Attach it as the primary IDE slave (CHS 134/16/63). The kernel only probes the
marked scratch partition at `/dev/hdb1` and expects 65,520 KiB of usable swap.

```sh
python3 tools/book386/swapdisk.py create book386-swap.img
```

In the guest, run `kerneltest`, then the following commands as root. Each
`swaptest` writes a log under `/var/tmp/` and checks the data and the slot
audit. `swaptest 16 drain` checks live `swapoff` and re-enables swap.

```sh
swaptest 16 full
swaptest 32 basic
swaptest 12 global
swaptest 16 drain
swaptest 48 basic
swaptest 64 basic
```

For x87 capture and comparison, see the [80387 conformance guide](tools/book386/x87/conformance/README.md).

## OPL3 sound and MIDI (A1–A4)

The kernel uses only the Yamaha OPL3 FM register interface, not the Sound
Blaster DSP or DMA. No FPU, Covox, host MIDI synth or new timer IRQ is required.
For 86Box use an ISA Sound Blaster 16 and Nuked OPL3; this is a functional
FM test configuration, not an exact model of the Book386 sound board.

After `make -j4 && make check && make book386-tests`, copy the rebuilt kernel
and the guest commands as described above. Copy `build/book386-tests/share/midi/`
into `/usr/share/midi/` in the guest. As root, create the device node once if
it is missing and check the hardware:

```sh
mknod /dev/opl3 c 240 0
chmod 600 /dev/opl3
dmesg | grep -i opl3
opltest
midiplay /usr/share/midi/gm-audition.mid
midiplay /usr/share/midi/gm-drums.mid
```

The MIDI player supports Standard MIDI File formats 0 and 1, tempo changes,
running status, pitch bend, volume/expression, velocity, stereo pan and sustain.
The original experimental instrument bank covers 128 melodic programs in
both two- and four-operator variants, plus 47 two-operator percussion mappings.
The balanced default allows up to four four-op voices (14 logical notes when
all four are occupied); `--max-4op` allows six (12 logical notes when all six
are occupied), and `--2op` allows 18 two-op voices. Free channels are allocated
dynamically, with two-op fallback and voice stealing if needed. Ctrl-C stops
playback. FM approximations are not sampled General MIDI instruments.

```sh
midiplay --2op /usr/share/midi/gm-audition.mid
midiplay --max-4op /usr/share/midi/gm-audition.mid
midiplay --check /usr/share/midi/gm-audition.mid
```

`--check` simulates register playback without sound. See
[the instrument bank](tools/book386/audio/BANK.md) and
[the driver and player notes](tools/book386/audio/README.md) for ABI, limitations,
and regression details. User-supplied MIDI songs are not redistributed here;
you can copy your own MIDI files into the guest.

## Covox digital audio (C1–C7E)

Configure 86Box with the LPT DAC / Covox Speech Thing at port `0x278`.
On the real Book386, enable the onboard Covox according to the hardware manual.
The DAC cannot be reliably autodetected. Install the rebuilt kernel and guest
utilities as above; create the root-only character device if missing:

```sh
mknod /dev/covox c 241 0
chmod 600 /dev/covox
covoxtest 8192
covoxplay 8192 song.raw
covoxplay -p 22050 song22k.raw
covoxplay -p -r 22050 -w song22k.wav
```

RTC mode (the current default) supports 2048, 4096 and 8192 Hz; `-p` selects
the experimental high-priority PIT clock with logical 100 Hz system ticks.
The recommended conservative rate is 8192 Hz. PIT 22050 Hz is a promising
higher-quality mode. 11025/16000 Hz have reported distortion; 32000 Hz appeared
to stall under load and 44100 Hz manual playback was severely distorted.
The WAV player downmixes integer 8/16-bit mono/stereo input to unsigned 8-bit
mono with integer resampling. Default WAV output is 8192 Hz; `-r RATE`
selects a rate, `-n` uses the source rate, `-d` enables dither, `-v` sets
volume, and `-x` explicitly enables experimental rates above 22050 Hz.
No FPU is required.

For a local raw recording, convert on a Linux host:

```sh
ffmpeg -i song.mp3 -ac 1 -ar 8192 -f u8 song.raw
ffmpeg -i song.mp3 -ac 1 -ar 22050 -f u8 song22k.raw
```

See [audio development status and roadmap](tools/book386/audio/AUDIO-STATUS.md),
[driver notes](tools/book386/audio/COVOX.md), and the
[C6 benchmark scripts](tools/book386/audio/covox-validation/README.md).
Private music is not redistributed. Do not run experimental high rates on
an irreplaceable disk image; retain a validated C7E fallback.

## Validation status

The V047 development image passed these tests on the 16 MiB 386SX
configuration in 86Box. Times are from that run.

| Workload | Result |
| --- | --- |
| 16 MiB with fork, copy-on-write, pipe and unmap | Pass, 58.671 s |
| 32 MiB basic | Pass, 133.848 s |
| Two 12 MiB processes | Pass, 94.446 s with 1,716 cross-process page-outs |
| Live swap drain | Pass, 37.663 s with 2,111 page-ins |
| 48 MiB and 64 MiB basic | Pass, 211.208 s and 288.905 s |

The swap runs reported no slot mismatches or swap I/O errors. The V047 guest
kernel suite reported zero failures, including the x87 tests and a read-only
ext2 fixture check. The source fork has its own clean build and host checks.
The C7E development kernel has booted and passed guest regressions in
86Box; validation on physical Book386 hardware is pending.

Open work includes networking under swap pressure, deliberate RAM and swap
exhaustion recovery, and comparison with a physical 80387. The x87 host mock
matched 926 of 934 cases against a modern x87 reference, with eight differences
under review. Swap currently supports the dedicated marked ATA partition.
OPL3 tone output (A1) and MIDI playback (A2) were reported working in 86Box
using the Sound Blaster 16 with Nuked OPL3. AdLib Gold was silent in that
configuration. A3/A4 instrument and voice-allocation host simulations pass;
audible quality, timing under load, and the real Book386 remain unverified.
Covox C3 and C5 guest kernel regressions passed with zero failures. C6 host
checks passed and four concurrent 60-second PCM tests (8192–22050 Hz) reported
zero queue underruns, including actual swap activity with a clean slot audit.
The 32 kHz short test passed sample accounting, but the concurrent run
appeared to freeze and was interrupted. C6's final guest kerneltest and
44.1 kHz automated tests were not reached. Guest clocks and sample counters
alone cannot establish real-time accuracy or audible quality.

C7E adds cache-first memory reclamation, a soft 50% buffer-cache budget,
watchdog recovery, emergency diagnostics and fixed-point WAV resampling.
All seven C7E guest test phases passed; normal full-file read and decode
required no swap, real 16 MiB pressure exercised paging without integrity
errors, and all three full 8192 Hz playback runs delivered every sample.
RTC playback timing remains inaccurate under load; PIT guest timing is not
independent wall-clock evidence. See [C7E results](tools/book386/audio/C7E-RESULTS.md)
and [C7E test instructions](tools/book386/audio/c7-validation/README.md).

Next: C7F independent audio timing, interrupt latency and higher-rate endurance;
C8 OSS compatibility; C9 fixed-point MP3 feasibility; C10 tracker playback;
C11 software wavetable synthesis; C12 integrated audio and hardware validation.
The broader goal remains a complete installable lightweight Unix-like system.
Physical 387SX context isolation and real Book386 testing are outstanding.

## License

Fiwix is licensed under the [MIT License](LICENSE). Upstream notices and
credits are retained. The bundled [Berkeley SoftFloat](softfloat/COPYING.txt)
uses the BSD 3-Clause License. lwIP's BSD license and notices are included in
the original upstream `lwip-STABLE-2_2_1_RELEASE.tar.gz` source archive.
