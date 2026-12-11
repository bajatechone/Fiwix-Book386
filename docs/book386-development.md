# Book386 development

The [README](../README.md) covers the shared preview disk. Use separate targets below when you are working on the kernel, emulators, or guest packages independently.

## Standalone emulator commands

`make build-86box` builds the pinned 86Box 7.0 development revision `d5bd34e6a` using already-installed dependencies. It installs the executable and ROM set in `build/emulators/86box/7.0-dev/install/`. The reference is the ICOP-6021 at 40 MHz, without a coprocessor, with 16 MiB RAM and the CPU interpreter.

Use `make run-86box VM_DIR=/path/to/older-vm PROFILE=existing` for an older VM folder with its own `86box.cfg` or `start-86box.py`. On manually prepared ICOP-6021 VMs, BIOS setup may need IDE auto-detection and the parallel port at `0x278` for Covox. The shared preview includes those settings.

`make build-qemu` builds QEMU 10.2.1 and the project’s device and BIOS additions under `build/emulators/qemu/install/`. `make install-qemu` installs the stock distro build for standard VGA testing. Use `make run-qemu IMAGE=/path/to/disk.raw` to boot a compatible raw IDE disk. By default this lower-level target uses temporary writes; pass `QEMU_SNAPSHOT=0` to save changes.

| QEMU option | Purpose |
| --- | --- |
| `QEMU_CPU=386sx` | Patched 386SX CPU model and SeaBIOS. The default 486 model can execute x87 even with its FPU flag hidden. |
| `QEMU_VIDEO=gd5428` | 2 MiB ISA GD5428 with the same pinned `5428.bin` ROM as 86Box. Enable the GD5428 boot entry for banked VBE. |
| `QEMU_NET=rtl8019as` | Realtek RTL8019AS ISA Plug and Play through user-mode networking, matching the card in the 86Box profile. Default in `preview-qemu`. |
| `QEMU_NET=1` | Stock-compatible ISA NE2000 at I/O `0x300`, IRQ 9, through user-mode networking. |
| `QEMU_NET=0` | No network adapter. Default in `run-qemu`. |
| `QEMU_OPL3=1` | OPL3 at `0x388`, using the [Nuked OPL3 core](https://github.com/nukeykt/Nuked-OPL3). |
| `QEMU_COVOX=1` | Parallel DAC at `0x278` for native Covox and OSS PCM. |

For a manually configured SLiRP VM, configure `eth0` inside the guest with address `10.0.2.15`, netmask `255.255.255.0`, gateway `10.0.2.2`, and DNS `10.0.2.3`. In either emulator, `ping -c 3 10.0.2.2` checks the guest-to-gateway path.

The local QEMU RTL8019AS starts inactive and Fiwix configures it through
ISA Plug and Play. It supports one card, the RTL8019AS identification and
IRQ readback registers, and 16 KiB of packet SRAM. It uses QEMU's shared
NE2000 packet engine. EEPROM programming and a boot ROM are not emulated.
In the QEMU 386SX desktop preview, Fiwix detected the card through ISA PnP,
brought up `eth0` at `10.0.2.15`, and received all three gateway ping
replies. The ISA NE2000 fallback also passed the gateway ping.

## Kernel and guest tests

Make changes for a 40 MHz 386SX, 16 MiB RAM, and no hardware FPU. Prefer integer or fixed-point math in hot paths. Compare speed, peak memory, and binary size on the 86Box reference profile.

`make -j"$(nproc)"` builds `fiwix` and `System.map.gz`. `make check` checks that build and runs host tests. `make guest-tests` independently builds optional guest tools and fixtures in `build/book386-tests/`. Run guest tests in a disposable VM copy when you need to keep the main disk clean.

Inside the shared guest, `grep Swap /proc/meminfo` reports `SwapBacking: file` and `SwapTotal: 65520 kB`. That is 64 MiB less the reserved 16 KiB. The swapfile starts after the boot filesystem checks and is released before the root filesystem is remounted read-only on shutdown.

## Build and install guest packages

```sh
make -j"$(nproc)" packages
make -j"$(nproc)" package-mpg123 FIWIX_CC=/path/to/i386-pc-fiwix-gcc
```

The targets are independent. `packages` builds the static `ossplay`, `covoxplay`, and `midiplay` programs. `package-mpg123` needs the Fiwix cross-compiler and matching Newlib. Both print the `.ipk` filename they create under `build/packages/`.

Shut down the guest before attaching its disk on the host. Copy the `.ipk` into the second partition (ext2 root), unmount it, then boot and run `opkg install /path/to/package.ipk` inside FiwixOS. The shared preview already contains standalone copies of the players.

The OSS default is 8,192 Hz unsigned 8-bit mono. Applications can request supported rates from 8,000 through 48,000 Hz, mono or stereo, and unsigned 8-bit or signed 16-bit little-endian PCM. The kernel converts the input as needed.
For a quick QEMU audio check run the WAV or OSS demos, which use PIT timing. QEMU's 8,192 Hz RTC playback can run slow. For example:

```sh
covoxplay -p -r 22050 -w file.wav
mpg123 -2 -m -e u8 -a /dev/dsp1 song.mp3
```

The second command selects half-rate, mono PCM on the PIT-backed OSS device; a 44.1 kHz source works with that mode. MP3 real-time playback on the 40 MHz reference hardware is not established.

## Preserve an older image

The [C8 portable bundle](https://github.com/bajatechone/Fiwix-Book386/releases/tag/c8-86box-tech-preview.1) has its own disk and launcher. To replace only a Book386 kernel in a working copy, shut down and close the emulator. Mount the first partition offline and copy the new kernel and map to the filenames already used by that image’s GRUB entry. Unmount before launching. Retain the original kernel and entries as a fallback.

## Experimental DOS monitor

`make -j"$(nproc)" package-dos` builds the monitor and its DOS memory
drivers as `build/packages/fiwix-book386-dos_*_i386.ipk`. A fresh preview
includes the monitor. For an existing installation, install the package
using `opkg` and use a kernel and desktop compositor that include the DOS
monitor support. The package does not contain DOS, game binaries, or WADs.

From the desktop, choose **DOS** with a 1.44 MiB boot floppy at `~/dos.img`.
An optional MBR-partitioned DOS disk at `~/dos-hard.img` is exposed as drive
`0x80`. Both backing images are opened read-only. The monitor keeps up to
512 changed sectors (256 KiB across both drives) in memory; changes are
discarded when the DOS window closes. To run from a shell, use
`book386-dos FLOPPY.img [HARD.img]`. The boot test used the FreeDOS 1.4
Floppy Edition `144m/x86BOOT.img`, with `FDCONFIG.SYS` configured to start
FreeCOM directly and `FDAUTO.BAT` set to skip the installer.

The monitor runs under the signed-in account. The kernel executes the
16-bit guest in VM86 with hardware I/O denied; IRQs and faults return to
the monitor. The Fiwix-specific `VM86_RUN_PM` entry also runs protected-mode
clients at ring 3. The monitor implements a subset of DPMI, including
descriptors, linear memory allocation, and simulated real-mode interrupts.
Protected-mode guests share the monitor's userspace address space. Upstream
DOSEMU/DOSEMU2 is not supported: this kernel entry does not expose Linux
`vm86plus` or `modify_ldt`, and there is no Fiwix build of either upstream
runtime in the package. A DOSEMU 1.4 cross-build probe with the FiwixOS 3.6
Newlib toolchain reached configure's glibc check. With that check bypassed
and the configure target set to Fiwix, the build stopped at the missing
`src/arch/fiwix/Makefile.main` platform backend.

The display supports BIOS text, packed 320×200 VGA, and a partial Mode X
implementation. Sound Blaster 8-bit DMA playback goes through `/dev/dsp1`.
AdLib/OPL register writes and MPU-401 UART MIDI, synthesized with the
project's General MIDI instrument bank, go through `/dev/opl3`. The current
OPL3 driver restricts access to root.

For the implemented EMS calls, place
`/usr/share/book386/dos/BOOKEMS.SYS` from the package on the DOS boot image
and add `DEVICE=A:\BOOKEMS.SYS` to `FDCONFIG.SYS`. The monitor supports
four page-frame slots and 24 conventional mapping slots. It shares memory
between aliases through a private, unlinked backing file in `/tmp`.
For FreeDOS high and upper memory, copy `BOOKXMS.SYS` from the same
directory to the floppy, load it with `DEVICE=A:\BOOKXMS.SYS`, and set
`DOS=HIGH,UMB`. This driver provides the HMA and upper-memory blocks; it
does not allocate extended-memory handles for DOS programs.

RealDOOM 0.89 needs more low conventional memory than the tested FreeCOM
shell left available. For a floppy dedicated to RealDOOM, copy
`/usr/share/book386/dos/BOOKDOOM.COM` to it and use this `FDCONFIG.SYS`:

```ini
DEVICE=A:\BOOKXMS.SYS
DOS=HIGH,UMB
FILES=8
BUFFERS=4
LASTDRIVE=C
FCBS=1,0
STACKS=0,0
DEVICEHIGH=A:\BOOKEMS.SYS
SHELL=A:\BOOKDOOM.COM /E:160
```

Put `DOOM.EXE`, `DOOMCODE.BIN`, `DOOMDATA.BIN`, the configuration, and the
IWAD in the root directory of `C:`. The small shell launches `C:\DOOM.EXE`;
game arguments can follow `/E:160` on the `SHELL=` line. A focused DOS
graphics window whose guest hooks the keyboard receives key-down and
key-up scan codes. The desktop releases held keys when focus changes and
uses translated input at the DOS prompt. The local game configurations
bind fire to **F** (`key_fire 33`). **F6** switches keyboard focus between
the DOS window and terminal. The local QEMU SDL frontend releases held
keys on host focus loss.

For a faster FastDoom 1.3.0 QEMU preview, use this command in `FDAUTO.BAT`
after switching to `C:`:

```dos
FDOOM13H -warp 1 1 -flatterSpan -nomelt -novsync -fps
```

Simplifying floor and ceiling rendering (`-flatterSpan`) made the biggest
difference in the short QEMU timedemo. The command keeps the default
viewport and wall detail, skips the melt transition and retrace waits,
and uses the Sound Blaster and MIDI settings in `FDOOM.CFG`. For a
smaller viewport and lower horizontal detail,
add `-size 7 -potato`; `-flatsky` also simplifies the sky. The monitor
publishes changed DOS frames at most once every 60 ms, so the game's
internal frame counter can exceed the visible update rate.

During a scripted QEMU movement and firing run with MIDI and Sound Blaster
effects, the previous monitor had 34 unchanged-frame gaps longer than
0.5 seconds. The longest gap was 2.17 seconds and had no IDE reads. After
batching protected-mode single-step traps in the kernel, the same run had
no gaps longer than 0.5 seconds at a 150 ms screenshot sampling interval.
The monitor still handles instructions that read or restore the guest's
virtual interrupt flag.

QEMU fault injection also exercised a read failure on the ext2-backed DOS
disk. The ATA driver rejects a completion with no valid data, and the
monitor retries a backing-file I/O error once from the original offset.
A single DOS BIOS call returned the expected data after a one-shot fault
and returned an error when both attempts failed. A separate 56-second
FastDoom E1M7 replay with effects and MIDI had no sampled frame gap above
0.22 seconds, at a 100 ms sampling interval.

On patched QEMU, the desktop ran FreeDOS `VER` in its DOS window. A DOS
probe drew a Mode 13h frame, received a Sound Blaster DMA completion
interrupt, and produced captured audio. An EMS probe verified that two
frame slots and a conventional slot could alias the same logical page.
A separate MPU-401 probe exercised MIDI playback through OPL3. A DPMI
probe allocated and freed a descriptor and a linear memory block, called
real-mode BIOS and DOS services, and returned to the FreeDOS prompt.
To rerun that probe, build `make guest-tests`, copy
`build/book386-tests/dos/DPMICHK.COM` to the floppy, and run `DPMICHK` in
FreeDOS. The DOS `.ipk` installed via `opkg` in a disposable QEMU guest;
the installed monitor booted FreeDOS in the desktop window.

RealDOOM 0.89 and FastDoom 1.3.0 both completed a 220-tic excerpt of
shareware `DEMO1` in QEMU. RealDOOM used Mode X and `BOOKDOOM.COM`; FastDoom
used DOS/32A and packed VGA (`FDOOM13H.EXE`, with its `TEXT`, `DATA`, and
`LEVELS` files). These runs do not measure Book386 hardware performance.
Both games responded to fire and Escape in QEMU. Separate WAV captures
verified music (AdLib in RealDOOM, General MIDI in FastDoom) and Sound
Blaster PCM during gameplay. The 40 MHz 86Box
profile passed the kernel VM86 probe and reached the FreeDOS prompt after
the kernel blocked nested IRQs until DOS trap entry had restored its data
segments. The DOS desktop test used the GD5428 video option. FastDoom
reached the start of the VGA screen transition there, but did not advance
to a gameplay frame during the five-minute run. Polling the virtual PIT
on frequent guest exits as well as host IRQs did not clear that stall.

## Physical Book386 and releases

The intended target is a bootable FiwixOS installation on a spare IDE CompactFlash card. The [Book386 manual](https://www.8086cpu.com/static/upload/file/20260727/1785134353245479.pdf) lists **Fn+6** for the onboard Covox on supported models. An external DAC uses I/O `0x278`. Physical CF behavior, network, and audio still need testing.

Cut whole-project revisions (`r1`, `r2`, …) from `book386` with a [changelog entry](../CHANGELOG.md) and an annotated tag. Keep existing release links; C8 and C9 denote historical milestones.
