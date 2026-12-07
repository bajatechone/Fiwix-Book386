# Fiwix-Book386

FiwixOS for the Book386: a 40 MHz 386SX with 16 MiB of RAM. Try it in QEMU or 86Box from the same checkout and the same VM disk.

## Build on Linux

On Ubuntu or Debian, install the common dependencies (enable Universe on Ubuntu):

```sh
sudo apt update
sudo apt install git build-essential gcc-multilib python3 e2fsprogs patch lame
git clone --branch book386 https://github.com/bajatechone/Fiwix-Book386.git
cd Fiwix-Book386
```

**QEMU** builds the patched emulator on first launch:

```sh
sudo apt install ninja-build pkg-config python3-venv libglib2.0-dev \
    libpixman-1-dev libslirp-dev libsdl2-dev
make -j"$(nproc)" preview-qemu
```

**86Box** uses the pinned Book386 reference setup:

```sh
make -j"$(nproc)" install-86box  # first time only
make -j"$(nproc)" preview-86box
```

Log in as **`root` / `root`** and run `book386-demo` for WAV, OSS PCM, MIDI, MP3, or a network check. The first launch downloads a verified FiwixOS 3.6 base and creates a 1 GiB disk with networking, players, demo files, and a 64 MiB swapfile that starts automatically.

### Choose a video mode

Text mode is first in GRUB. The other Book386 entries use the same disk:

| To try | Launch | GRUB entry |
| --- | --- | --- |
| GD5428 in 86Box | `make -j"$(nproc)" preview-86box VIDEO=gd5428` | **GD5428 VBE 640x480x16** |
| GD5428 in QEMU | `make -j"$(nproc)" preview-qemu VIDEO=gd5428` | **GD5428 VBE 640x480x16** |
| Generic QEMU framebuffer | `make -j"$(nproc)" preview-qemu` | **QEMU VESA framebuffer 800x600x32** |

Both GD5428 profiles use the same Cirrus VGA ROM. QEMU is useful for functional checks; use 86Box for Book386 timing. MP3 decoding can run slower than real time on the 386SX. The original FiwixOS entries are still available in GRUB.

### Keep or move your VM

The portable VM folder is **`build/images/preview/`**. It holds `FiwixOS-Book386.raw`, a relative-path `86box.cfg`, and the 86Box BIOS settings. The launchers and emulator builds live in the checkout.

Both preview launchers save changes to that disk. Shut down the guest and close the emulator before switching or copying the folder. The launchers reject a second launch while the disk is in use. Use `QEMU_SNAPSHOT=1` with `preview-qemu` for a session whose writes should be discarded.

To reuse a moved folder from any checkout with the emulator set up, pass its path:

```sh
make -j"$(nproc)" preview-qemu VM_DIR=/path/to/preview
```

Use a new `VM_DIR` to start over. Existing images are never replaced. `make prepare-preview` builds the disk without launching it. `make prepare-image` and `make prepare-image-vbe` are aliases for that same disk builder.

## Develop and test

```sh
make -j"$(nproc)"          # kernel and System.map.gz only
make -j"$(nproc)" check    # instruction-set checks and host tests
make -j"$(nproc)" guest-tests
```

- [Development guide](docs/book386-development.md): standalone emulators, packages, and old images.
- [GD5428 console](docs/video/book386-gd5428.md) · [Audio status](tools/book386/audio/AUDIO-STATUS.md) · [Changelog](CHANGELOG.md)

Physical Book386 boot, networking, and audio still need hardware validation. The project’s first whole-project release is planned as `r1`.

## License

[MIT](LICENSE), with [upstream Fiwix credits](README.upstream.md) and component licenses retained.
