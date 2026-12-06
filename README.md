# Fiwix-Book386

Fiwix-Book386 adapts Fiwix, a small Unix-like operating system by Jordi Sanfeliu, for the Book386 laptop. This repository builds the kernel and console tools for an existing bootable FiwixOS disk image. [Upstream Fiwix](https://github.com/mikaku/Fiwix)

**The `book386` branch includes C8 OSS playback and the C9 GD5428 framebuffer console.** The console and audio results come from 86Box.

## What it can do

- Run a text console on a 386SX with 16 MiB of RAM. The kernel handles floating-point math in software, so a math coprocessor is optional.
- Run programs that use the 486 `CMPXCHG` instruction. The kernel emulates it on the 386 so musl's locking code can run without an illegal-instruction error from that instruction.
- Use `/swapfile` on the main disk when RAM fills up. Fiwix finds the disk space set aside for the file when it turns swap on, then uses that space directly. A separate swap partition or drive is optional.
- Use wired networking through the Book386's Realtek RTL8019AS Ethernet adapter on models that have it.
- Play MIDI through OPL3 and digital audio through a Covox-compatible sound device. [Sound tools](tools/book386/audio/README.md)
- Let an Open Sound System (OSS) player send uncompressed audio through `/dev/dsp` and adjust playback volume through `/dev/mixer`. The driver accepts 8-bit unsigned or 16-bit signed little-endian audio, mono or stereo, at input rates from 8 to 48 kHz. It converts that input to 8-bit mono at 8,192 samples per second for the default Covox output.

With C8, the console test player streamed a 44.1 kHz stereo WAV from disk while the guest ran a disk checksum and an integer workload. It played all 131,072 converted samples without the playback queue running empty. The in-memory test also passed. Compatibility with other OSS applications is still open. [C8 test results](tools/book386/audio/C8-RESULTS.md) · [Development changelog](CHANGELOG.md)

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
sudo apt install git build-essential binutils python3
git clone --branch book386 https://github.com/bajatechone/Fiwix-Book386.git
cd Fiwix-Book386
make -j4
make book386-tests
```

The build creates `fiwix` (the kernel), `System.map.gz` (for diagnostics), and console tools and test audio under `build/book386-tests/`. Run `make check` to run the host tests on a Linux system that can execute 32-bit x86 programs.

## Install into a FiwixOS image

Start with a bootable FiwixOS image and shut down its guest. Work on a copy. Put the new `fiwix` and `System.map.gz` where the image already stores the kernel. On the test image that is the first partition, which FiwixOS mounts as `/boot`. Keep its boot menu, root disk setting and disk geometry. Copy `ossplay`, `covoxplay`, and `midiplay` from `build/book386-tests/bin/` into `/usr/bin` on the root partition. Keep all three files executable.

## Run in 86Box

The tested setup used the **[ALi M1217] AAEON SBC-350A** machine with an Intel 386SX at 40 MHz, 16 MiB of RAM, no math coprocessor, and a Cirrus Logic GD5401 ISA display adapter. The tests used the CPU interpreter. Use the copied image as the first IDE drive and keep the image's original geometry. In **Ports (COM & LPT)**, enable LPT2 at `0x278` and select **LPT DAC / Covox Speech Thing**. [86Box port settings](https://86box.readthedocs.io/en/latest/settings/ports.html)


```ini
[Machine]
cpu_family = i386sx
cpu_multi = 1
cpu_speed = 40000000
cpu_use_dynarec = 0
machine = sbc350a
mem_size = 16384

[Video]
gfxcard = cl_gd5401_isa

[Input devices]
keyboard_type = keyboard_at
mouse_type = logibus
tablet_type = none

[Network]
net_01_card = ne2kpnp
net_01_link = 0
net_01_net_type = slirp
net_02_link = 0
net_03_link = 0
net_04_link = 0

[Storage controllers]
hdc_1 = none

[Hard disks]
hdd_01_fn = FiwixOS-COVOX-C8.img
hdd_01_ide_channel = 0:0
hdd_01_parameters = 63, 16, 2080, 0, ide
hdd_01_speed = ramdisk
hdd_02_fn = Fiwix-SWAP-C8.img
hdd_02_ide_channel = 0:1
hdd_02_parameters = 63, 16, 134, 0, ide
hdd_02_speed = ramdisk

[Realtek RTL8019AS #1]
mac = ce:09:4f

[Novell NE2000 #1]
mac = d4:33:64
irq = 9

[File (COM) #1]
path = serial.log
append = 1
flush = 1
input_loop = 0

[Ports (COM & LPT)]
lpt2_device = lpt_dac
lpt2_enabled = 1
serial1_device = file

[AdLib Gold #1]
surround = 0
receive_input = 0

[Sound]
sndcard = sb16

[System MIDI]
midi = 0
```

## Intended Book386 setup

The Book386 has a 40 MHz 386SX, 16 MiB of RAM, VGA, and an IDE CompactFlash drive. The intended setup is a bootable FiwixOS installation on a spare card with this kernel and the same console tools. Enable the built-in Covox registers on models that have them. The vendor's guide lists **Fn+6** as the toggle. For an external Covox-compatible adapter, use a parallel port whose data address is `0x278`. The driver sends one byte per sample to that address, where the sound board converts it to analog audio. [Book386 manual](https://www.8086cpu.com/static/upload/file/20260727/1785134353245479.pdf) · [Book386 sound board](https://www.8086cpu.com/lm6/112.html)

**Booting from CompactFlash, networking, and audio on a physical Book386 still need hardware testing.** The published measurements are from 86Box.

## License

[MIT](LICENSE), with [upstream credits](README.upstream.md) and license notices retained. [Berkeley SoftFloat](softfloat/COPYING.txt) and lwIP retain their own notices.
