# Fiwix-Book386

Fiwix-Book386 adapts Fiwix, a small Unix-like operating system by Jordi Sanfeliu, for the Book386 laptop. This repository builds the kernel and console tools for an existing bootable FiwixOS disk image. [Upstream Fiwix](https://github.com/mikaku/Fiwix)

**Start here:** [Build and run in 86Box](#build-on-linux) or [build FiwixOS packages on Linux](#build-fiwixos-packages-on-linux). Standard VGA is the default test setup; the [GD5428 framebuffer](#graphics-on-the-386sx) is optional. You don't need a physical Book386 to work on the kernel.

## Project revisions

Fiwix-Book386 uses one revision for the whole project: `r1`, `r2`, `r3`, and so on. A revision covers the kernel, drivers, tools, and docs at the same commit on `book386`. When cutting a revision, add an entry to [CHANGELOG.md](CHANGELOG.md) and tag that commit (for example, `git tag -a r1 -m "Fiwix-Book386 r1"`). If you publish an emulator bundle, use the same revision in its filename, such as `Fiwix-Book386-r1-86Box.zip`.

`r1` is the planned first revision under this scheme. The older audio and graphics milestone names identify historical test results.

## What it can do

- Run a text console on a 386SX with 16 MiB of RAM. The kernel handles floating-point math in software, so a math coprocessor is optional.
- Run programs that use the 486 `CMPXCHG` instruction. The kernel emulates it on the 386 so musl's locking code can run without an illegal-instruction error from that instruction.
- Use `/swapfile` on the main disk when RAM fills up. Fiwix finds the disk space set aside for the file when it turns swap on, then uses that space directly. A separate swap partition or drive is optional.
- Use wired networking through the Book386's Realtek RTL8019AS Ethernet adapter on models that have it.
- Play MIDI through OPL3 and digital audio through a Covox-compatible sound device. [Audio status](tools/book386/audio/AUDIO-STATUS.md)
- Let an Open Sound System (OSS) player send uncompressed audio through `/dev/dsp` and adjust playback volume through `/dev/mixer`. The driver accepts 8-bit unsigned or 16-bit signed little-endian audio, mono or stereo, at input rates from 8 to 48 kHz. It converts that input to 8-bit mono at 8,192 samples per second for the default Covox output.

In 86Box, the console test player streamed a 44.1 kHz stereo WAV from disk while the guest ran a disk checksum and an integer workload. It played all 131,072 converted samples without the playback queue running empty. The in-memory test also passed. Compatibility with other OSS applications is still open. [OSS playback test results](tools/book386/audio/C8-RESULTS.md)

## Graphics on the 386SX

Standard VGA text mode is the default. The optional **GD5428 VBE
640×480×16** entry runs an 80×30 framebuffer console on a Cirrus GD5428
ISA card. A rebuilt GRUB stage2 selects the banked VBE 1.2 mode, and
the kernel draws through the card's 64 KiB window.

For **fast text and scroll**, use the patched GRUB stage2, select VBE
mode `0x111` with `vbeset 0x111`, and add `gd5428_blt gd5428_glyphs`
to that entry's kernel line. Leave the standard VGA entry as the default.
With `gd5428_blt` alone, the card scrolls and clears rows while the CPU
draws new characters.

With `gd5428_glyphs`, the card expands each 8×16 monochrome character
into RGB565 pixels in video RAM. The driver restores the VGA registers
used by CPU writes after each draw to prevent alternating blank pixel rows.
The kernel checks the output before enabling acceleration and falls back
to software if the check fails or the engine times out. Clean text and
scrolling were verified in 86Box. Physical hardware validation and a
corrected text-throughput benchmark are pending.

The [graphics setup guide](docs/video/book386-gd5428.md) covers the 86Box
adapter, GRUB installation, optional boot entries and the separate V20
Bochs software graphics test. The GD5428 fast path is for the kernel
console. SVGAlib, Doom and X would need their own graphics driver
support to use the Cirrus engine.

On a matching Book386 profile, add `book386_cpu=386sx-40` for the
nominal clock and bus widths in `/proc/cpuinfo`. The report also shows
hardware FPU detection, software x87 support, and 386 CMPXCHG compatibility.

## Build on Linux

On an x86 Linux desktop such as Debian, Ubuntu or Pop!_OS, run:

```sh
sudo apt update
sudo apt install git build-essential binutils python3
git clone --branch book386 https://github.com/bajatechone/Fiwix-Book386.git
cd Fiwix-Book386
make -j"$(nproc)"
```

`make -j"$(nproc)"` uses all available host CPU threads to build `fiwix` (the kernel) and `System.map.gz` (for diagnostics). The emulator and mpg123 build recipes also default to all available threads. The [test suites](#optional-test-suites) are separate targets.

## Try the ready-to-use emulator preview

Start from the Linux checkout above. On Ubuntu, enable the Universe repository
for the emulator dependencies. The first launch downloads the verified
FiwixOS 3.6 disk archive (290 MiB) and prepares a 1 GiB guest disk. The preview
comes with SLiRP networking, OPL3 MIDI, Covox and OSS playback, mpg123, and demo
tracks. It keeps the original FiwixOS boot entries.

**86Box (Book386 reference setup):**

```sh
sudo apt install e2fsprogs lame patch
make -j"$(nproc)" install-86box
make -j"$(nproc)" preview-86box
```

The 40 MHz ICOP-6021 profile starts with IDE and the Covox parallel port
configured. For the accelerated 640×480 GD5428 VBE console, start a separate VM:

```sh
sudo apt install gcc-multilib
make -j"$(nproc)" preview-86box-vbe
```

**QEMU (quick preview):**

```sh
sudo apt install e2fsprogs lame patch ninja-build pkg-config python3-venv \
    libglib2.0-dev libpixman-1-dev libslirp-dev libsdl2-dev
make -j"$(nproc)" preview-qemu
```

This builds the project-local QEMU on first use and enables the 386SX CPU,
network, OPL3, and Covox. For a framebuffer console, select **Fiwix-Book386
(QEMU VESA framebuffer 800x600x32)** in GRUB.

In either emulator, log in as `root` with password `root` and run `book386-demo`.
You can also run `book386-demo wav`, `oss`, `midi`, `mp3`, or `net` directly.
Use the WAV or OSS demo for a quick PCM check; MP3 playback can run slower
than real time on the reference 386SX, and QEMU's RTC-timed playback can run
slow. The network demo checks the emulator's SLiRP gateway.

Launch commands reuse their prepared disks in `build/images/`. 86Box saves
guest changes; QEMU uses temporary writes. Close the standard preview in one
emulator before opening it in the other. To prepare a fresh copy without
replacing an existing disk, pass a new path, for example
`make -j"$(nproc)" preview-86box VM_DIR=build/images/another-preview`.

## Set up emulators on Debian or Ubuntu

On an x86 Debian-based host such as Ubuntu 26.04 LTS, run `sudo apt update` first. Ubuntu needs the Universe repository enabled for some emulator dependencies.

| Command | What it does |
| --- | --- |
| `make install-86box` | Installs host build dependencies with APT and builds the 86Box 7.0 development revision `d5bd34e6a` used by the preview. Installs it, the project profile, and a ROM set from the same development period in `build/emulators/86box/7.0-dev/install/`. |
| `make build-86box` | Builds and installs the same local copy without invoking APT, if the dependencies are already present. |
| `make run-86box VM_DIR="/path/to/extracted-vm"` | Runs a prepared VM with the [Book386 hardware profile](tools/book386/86box-book386.cfg). Pass the directory containing `86box.cfg` and the disk images. |
| `make install-qemu` | Installs Debian/Ubuntu's x86 QEMU and its graphical display support, including `qemu-system-i386`. |
| `make build-qemu` | Builds QEMU 10.2.1 locally with 386SX, OPL3, and Covox options. It does not run APT or require root. |

86Box is the reference emulator for Book386 testing. From the source checkout, pass a working copy of the extracted preview bundle:

```sh
make run-86box VM_DIR="/path/to/Fiwix-Book386-C8-Portable"
```

The project profile uses the **ICOP-6021**, whose ALi M6117 chipset matches the Book386. It sets a **40 MHz 386SX, no coprocessor, 16 MiB RAM, the CPU interpreter, ISA VGA, and IDE storage**. The launcher applies these settings to a temporary config and keeps the VM's disk paths and geometry. The first boot on this board may require entering BIOS setup and auto-detecting the IDE disks. For Covox tests, set the board's parallel port to `0x278` in BIOS.

To reproduce the published preview tests on the AAEON SBC-350A, add `PROFILE=existing` to the same command. Use that option for a manually configured [GD5428 framebuffer VM](docs/video/book386-gd5428.md) as well.

QEMU is useful for a quick boot check with a bootable raw IDE disk and the standard VGA menu entry:

```sh
make run-qemu IMAGE="/path/to/FiwixOS.raw"
```

This uses QEMU's ISA-only PC with 16 MiB RAM, standard VGA, IDE, and temporary disk writes. Networking is off by default; see [Configure networking in QEMU](#configure-networking-in-qemu).

The default QEMU CPU is still a 486; hiding its FPU flag does not disable x87 execution. Use the local QEMU build for an optional no-coprocessor 386 instruction check. Use 86Box for the 40 MHz Book386-like hardware profile and timing tests.

### Build QEMU locally and enable Book386 options

The source build uses the host's GCC, binutils, Make, Ninja, `patch`, `pkg-config`, Python 3 with virtual environment support, and development files for GLib, pixman, libslirp, and SDL2. On Debian or Ubuntu, the development packages are named `libglib2.0-dev`, `libpixman-1-dev`, `libslirp-dev`, and `libsdl2-dev`. The build downloads the pinned QEMU source and the [Nuked OPL3 core](https://github.com/nukeykt/Nuked-OPL3); the OPL3 license is kept with its source.

```sh
make build-qemu
make run-qemu QEMU_CPU=386sx QEMU_OPL3=1 QEMU_COVOX=1
```

The built emulator is `build/emulators/qemu/install/bin/qemu-system-i386`. `make run-qemu` prefers that copy when it exists. You can enable the options independently:

| Option | What it enables |
| --- | --- |
| `QEMU_CPU=386sx` | A 386 instruction-compatibility model with no 387, booting with a patched SeaBIOS. The machine still uses QEMU's ISA PC and MMU model; it does not reproduce the 386SX external bus, ALi chipset, or 40 MHz timing. |
| `QEMU_OPL3=1` | OPL3 FM/MIDI at `0x388`, through SDL audio. |
| `QEMU_COVOX=1` | Covox and OSS PCM through an 8-bit parallel DAC at `0x278`, using SDL audio. |
| `QEMU_NET=1` | ISA NE2000 networking. |

Install the [audio package](#install-our-packages-into-the-image) before testing playback. Inside FiwixOS, run `midiplay /path/to/song.mid` for OPL3 or `covoxplay -p -r 22050 -w /path/to/audio.wav` for Covox. Use the PIT mode (`-p`) in QEMU: the default 8192 Hz RTC mode played slowly in the retest. If the guest device nodes are missing, create the ones you need as root:

```sh
mknod -m 600 /dev/opl3 c 240 0
mknod -m 600 /dev/covox c 241 0
mknod -m 600 /dev/dsp c 14 3
mknod -m 600 /dev/dsp1 c 14 19
mknod -m 600 /dev/mixer c 14 0
```

With all four options enabled, the prepared FiwixOS image booted as an 80386, passed the software x87 smoke test, played the OPL3 drum audition, and received all three gateway ping replies. The PIT Covox player and both OSS devices reproduced a two-second 440 Hz test tone within 2 Hz in host audio captures.

### Configure networking in QEMU

Boot the Book386 kernel with QEMU networking enabled. If your current image has an older kernel, prepare a fresh image in a separate directory:

```sh
make prepare-image VM_DIR=build/images/book386-qemu
make run-qemu VM_DIR=build/images/book386-qemu QEMU_NET=1
```

`QEMU_NET=1` attaches an ISA NE2000 at I/O `0x300`, IRQ 9. The kernel probes it as `eth0`. QEMU's user-mode networking lets the guest make outbound connections through the host without setting up a network bridge.

### Configure networking in 86Box

The default Book386 profile uses the **Realtek RTL8019AS** adapter in **SLiRP** mode. To check a custom VM, open **Settings → Network**, select that adapter and SLiRP, and make sure the emulated cable is connected. The kernel probes this card as `eth0`.

### Configure FiwixOS for either emulator

With the default SLiRP network, run these commands as root **inside FiwixOS**:

```sh
ifconfig eth0 10.0.2.15 netmask 255.255.255.0 up
route add default gw 10.0.2.2 dev eth0
ping -c 3 10.0.2.2
```

For hostname lookups, use `nameserver 10.0.2.3` in `/etc/resolv.conf`. These addresses are on the emulator's private network. The QEMU launcher discards guest disk writes when it exits, so changes to guest config files are temporary there.

### Tested emulator setups

The prepared FiwixOS 3.6 image booted to login in standard VGA and received all three gateway replies in both setups:

| Emulator | Adapter |
| --- | --- |
| QEMU 10.2.1 with `QEMU_NET=1` | ISA NE2000 |
| 86Box 7.0 build 11138, ICOP-6021 profile | Realtek RTL8019AS |

The retest fixed an IDE startup race that could leave boot stuck during drive detection. If you prepared an image before the fix, build a fresh one with `make prepare-image VM_DIR=build/images/book386-updated` and pass the same `VM_DIR` when launching it. This keeps the older image intact.

## Boot your build in 86Box

To start from a fresh [official FiwixOS 3.6 disk](https://www.fiwix.org/downloads.html):

```sh
sudo apt install e2fsprogs
make install-86box
make -j"$(nproc)" prepare-image
make run-86box
```

`prepare-image` downloads the 290 MiB raw-disk archive from `fiwix.org`, checks its published SHA-256, and caches it in `build/images/downloads/`. It builds the kernel and creates `build/images/book386/FiwixOS-Book386.raw` (1 GiB) and a matching `86box.cfg`. GRUB defaults to **Fiwix-Book386 (standard VGA)** and still offers the original FiwixOS kernel. The build adds `/fiwix-book386` and `/System.map-book386.gz` to the boot partition. No root access is needed to prepare the disk.

The generated disk keeps guest changes. To make a fresh VM without replacing it, use `make prepare-image VM_DIR=build/images/another-vm`, then pass that same `VM_DIR` to `make run-86box`. After `make install-qemu`, `make run-qemu` also picks up the generated disk by default and uses temporary writes.

To add the optional audio players, follow [Install our packages into the image](#install-our-packages-into-the-image).

### Prepare an image with the GD5428 VBE option

On Ubuntu, install the additional 32-bit GRUB build dependencies, then prepare and boot a separate graphics-test image:

```sh
sudo apt install gcc-multilib patch
make -j"$(nproc)" prepare-image-vbe
make run-86box VM_DIR=build/images/book386-vbe PROFILE=existing
```

The VBE target downloads and checks the FiwixOS GRUB 0.97 sources and compatibility patch, applies our banked-VBE patch, builds stage2, and installs it in the new image. The generated VM config selects the AAEON SBC-350A with a Cirrus GD5428 ISA adapter. `PROFILE=existing` tells the launcher to use that generated config.

GRUB starts with **Fiwix-Book386 (standard VGA)** as the default. Select the second entry, **Fiwix-Book386 GD5428 VBE 640x480x16**, to test accelerated console text and scrolling. The upstream FiwixOS entries are still present. The [graphics guide](docs/video/book386-gd5428.md) also covers manual setup.

### Reuse an older preview image

1. Run `make install-86box` as described above, or use an existing [86Box](https://github.com/86Box/86Box/releases) installation with its [ROM set](https://86box.readthedocs.io/en/stable/usage/roms.html).
2. Extract a working copy of the [existing 86Box preview bundle](https://github.com/bajatechone/Fiwix-Book386/releases/tag/c8-86box-tech-preview.1). It includes the bootable FiwixOS disk images, emulator settings, and launcher. From the source checkout, run `make run-86box VM_DIR=...` as above. If you use an existing 86Box installation on your `PATH`, you can also run `python3 start-86box.py` from the preview directory. Check that the original image boots, then shut down the guest and close 86Box.
3. From the source checkout on Ubuntu, attach the main disk image from the working copy. Replace the example path below with the path to your extracted image:

   ```sh
   loop=$(sudo losetup --find --show --partscan /path/to/preview/FiwixOS-COVOX-C8.img)
   lsblk "$loop"
   ```

   The first partition is the guest's `/boot`. Once `lsblk` shows it, install the build there and detach the image before restarting 86Box:

   ```sh
   boot_dir=$(mktemp -d)
   sudo mount "${loop}p1" "$boot_dir" &&
       sudo cp fiwix System.map.gz "$boot_dir/"
   sudo umount "$boot_dir"
   sudo losetup -d "$loop"
   rmdir "$boot_dir"
   ```

4. Launch 86Box again and boot the standard VGA entry. Log in and check `uname -a` for the new kernel build timestamp.

## Optional test suites

The suites use the same source revision as the kernel. Build or run them only when you need them:

| Command | Purpose |
| --- | --- |
| `make guest-tests` | Build Fiwix programs, test scripts, and audio fixtures under `build/book386-tests/`. This works without building the kernel. |
| `make host-tests` | Run the host tests on Linux without building or booting the kernel. Use a host that can execute 32-bit x86 programs. |
| `make check` | Check the instruction set of an already-built `fiwix` binary, then run the host tests. |

Use a separate copy of the 86Box disk image for guest tests. With the VM off, copy only the programs and fixtures needed for the test to the guest's root partition. For example, copy `ossplay`, `covoxplay`, and `midiplay` from `build/book386-tests/bin/` to `/usr/bin` for audio testing; keep them executable. The guest tools and fixtures are never linked into `fiwix`.

## Build FiwixOS packages on Linux

Run `make packages` on Ubuntu with the same build tools as the kernel. It writes an installable `fiwix-book386-audio_*_i386.ipk` to `build/packages/`. This builds the standalone `ossplay`, `covoxplay`, and `midiplay` programs without building the kernel or test suites. A clean checkout at tag `r1` produces package version `1`; Git development builds use `0+git.<commit>`.

These players use Fiwix system calls directly and do not need a C library. Third-party packages that use libc will need host-side build recipes and a Fiwix-targeted toolchain with the matching Fiwix Newlib headers and libraries.

### Build the mpg123 package

Use a Linux-hosted `i386-pc-fiwix-gcc` with matching FiwixOS Newlib headers, libraries, and startup objects. If the compiler isn't on `PATH`, pass its executable path:

```sh
make package-mpg123 FIWIX_CC=/path/to/i386-pc-fiwix-gcc
```

This verifies the mpg123 1.34.0 source archive and writes `build/packages/mpg123_*_i386.ipk`. The static i386 build uses fixed-point decoding, integer sample output, and the Book386 OSS interface. Some command-line and C library code still uses Fiwix's software x87 emulation. The package omits network streaming and builds independently of the kernel and other players.

Copy the `.ipk` into the guest using the steps below and install it with `opkg install`, passing the actual filename. By default, `mpg123` plays through `/dev/dsp` as 8,192 Hz unsigned 8-bit mono, matching the Book386's RTC-driven Covox setting:

```sh
mpg123 song.mp3
```

Explicit rate, channel, and encoding options override those defaults. For half-rate playback of a 44.1 kHz MP3 on the PIT-backed OSS device, use `mpg123 -2 -m -e u8 -a /dev/dsp1 song.mp3`. See the [audio setup](#build-qemu-locally-and-enable-book386-options) for both device nodes. Use `-t` to benchmark decoding without audio output.

A fresh OSS device open reports 8,192 Hz, unsigned 8-bit mono. An application can query and use that format or explicitly request any supported combination of 8,000–48,000 Hz, unsigned 8-bit or signed 16-bit little-endian, and one or two channels. The kernel converts supported input to the DAC format as needed.

Installation with FiwixOS `opkg` and Covox playback were tested in QEMU. On the pinned 40 MHz no-FPU 86Box profile, a roughly three-second 128 kbps, 44.1 kHz joint-stereo clip took 8.1 seconds to decode with `-4 -0` (quarter rate, left channel only). A six-second 32 kbps, 16 kHz mono clip took 7.1 seconds with `-2`. Both measurements exclude audio output, so neither establishes real-time playback on the reference profile.

With the ICOP-6021 BIOS parallel port set to `0x278`, a follow-up 86Box test captured Covox output from both MP3s. The six-second mono clip took 9.5 seconds to play; the sixteen-second stereo clip was still playing when the one-minute test ended. The two-second WAV control played without underruns, so the MP3 playback path was slower than real time even though the Covox path could keep up with PCM.

### Target for new software

Build on Linux for a 40 MHz 386SX with 16 MiB RAM and no math coprocessor. The three standalone Book386 audio tools are static 32-bit i386 binaries built with software floating point and with MMX and SSE disabled. Prefer integer or fixed-point arithmetic for frequent operations such as audio conversion. Verify that the final executable, including any linked libraries, works on the no-FPU 86Box profile.

Start with `-O2`. Compare throughput, peak memory and binary size on the target profile before switching flags or adding caches, larger buffers, or dependencies. The Ubuntu host's speed and the QEMU smoke-test profile cannot tell us how a change will perform on a 386SX.

### Install our packages into the image

1. On Ubuntu, run `make packages` or `make package-mpg123` and note the `.ipk` filename it prints.
2. Shut down the guest and close the emulator. From the source checkout, attach the image and copy the `.ipk` to its root filesystem. Replace the example package filename below with the one your build produced. Partition `p2` is the root filesystem of the image created by `make prepare-image`.

   ```sh
   pkg=build/packages/fiwix-book386-audio_0+git.ba7313d_i386.ipk
   loop=$(sudo losetup --find --show --partscan build/images/book386/FiwixOS-Book386.raw) &&
       mnt=$(mktemp -d) &&
       sudo mount "${loop}p2" "$mnt" &&
       sudo install -Dm644 "$pkg" "$mnt/opt/book386-packages/${pkg##*/}"
   ```

   After the copy, unmount the filesystem and detach the image before starting the emulator:

   ```sh
   sudo umount "$mnt" && sudo losetup -d "$loop" && rmdir "$mnt"
   ```

3. Run `make run-86box`, or `make run-qemu QEMU_OPL3=1 QEMU_COVOX=1` for a temporary audio session. Boot the Book386 kernel and install the package as root **inside FiwixOS**. Use the same filename you copied:

   ```sh
   cd /opt/book386-packages
   opkg install ./fiwix-book386-audio_0+git.ba7313d_i386.ipk
   opkg files fiwix-book386-audio
   ```

   The players are installed in `/usr/bin`. Use 86Box for an install you want to keep: `make run-qemu` discards guest writes when it exits.

## Intended Book386 setup

The Book386 has a 40 MHz 386SX, 16 MiB of RAM, VGA, and an IDE CompactFlash drive. The intended setup is a bootable FiwixOS installation on a spare card with this kernel and the same console tools. Enable the built-in Covox registers on models that have them. The vendor's guide lists **Fn+6** as the toggle. For an external Covox-compatible adapter, use a parallel port whose data address is `0x278`. The driver sends one byte per sample to that address, where the sound board converts it to analog audio. [Book386 manual](https://www.8086cpu.com/static/upload/file/20260727/1785134353245479.pdf) · [Book386 sound board](https://www.8086cpu.com/lm6/112.html)

**Booting from CompactFlash, networking, and audio on a physical Book386 still need hardware testing.** The published measurements are from 86Box.

## License

[MIT](LICENSE), with [upstream credits](README.upstream.md) and license notices retained. [Berkeley SoftFloat](softfloat/COPYING.txt) and lwIP retain their own notices.
