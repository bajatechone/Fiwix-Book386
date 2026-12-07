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
| `QEMU_NET=1` | ISA NE2000 at I/O `0x300`, IRQ 9, connected to user-mode networking. |
| `QEMU_OPL3=1` | OPL3 at `0x388`, using the [Nuked OPL3 core](https://github.com/nukeykt/Nuked-OPL3). |
| `QEMU_COVOX=1` | Parallel DAC at `0x278` for native Covox and OSS PCM. |

For a manually configured SLiRP VM, configure `eth0` inside the guest with address `10.0.2.15`, netmask `255.255.255.0`, gateway `10.0.2.2`, and DNS `10.0.2.3`. The 86Box profile uses an ISA RTL8019AS. In either emulator, `ping -c 3 10.0.2.2` checks the guest-to-gateway path.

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

## Physical Book386 and releases

The intended target is a bootable FiwixOS installation on a spare IDE CompactFlash card. The [Book386 manual](https://www.8086cpu.com/static/upload/file/20260727/1785134353245479.pdf) lists **Fn+6** for the onboard Covox on supported models. An external DAC uses I/O `0x278`. Physical CF behavior, network, and audio still need testing.

Cut whole-project revisions (`r1`, `r2`, …) from `book386` with a [changelog entry](../CHANGELOG.md) and an annotated tag. Keep existing release links; C8 and C9 denote historical milestones.
