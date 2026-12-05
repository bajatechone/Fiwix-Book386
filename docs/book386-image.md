# Install Book386 Fiwix into an existing disk image

Build the source with `make -j4` and `make book386-tests` first. Start with
a bootable FiwixOS disk image and its existing bootloader, such as GRUB.
The kernel and drivers are already part of the build. These steps install
the built files into a copy of the disk.

## Copy the image

If you need a starting image, download `FiwixOS-COVOX-C6.img.zip`
from the earlier public 86Box download. From the source directory, unpack
it with the command below. [Starter image download](https://github.com/bajatechone/Fiwix-Book386/releases/tag/86box-preview-2026-12-02)

```sh
unzip -n "/path/to/FiwixOS-COVOX-C6.img.zip" -d ../book386-base
```

Power off the guest. Set `original` to the path of your existing raw
FiwixOS image. The example uses the newly unpacked starter image. The
copy gets a fresh filename. Stop if a command fails.

```sh
original="../book386-base/FiwixOS-COVOX-C6.img"
image=$(mktemp --suffix=.img ./FiwixOS-Book386.XXXXXX)
cp --reflink=auto --sparse=always -- "$original" "$image"
loop=$(sudo losetup --find --show --partscan "$image")
lsblk -f "$loop"
```

## Install the files

The development image has two ext2 partitions. The first holds the kernel
and GRUB files. The second holds the main FiwixOS filesystem. Check the
partition layout before mounting. For an image with a single root
partition, mount it once and use its existing kernel location, usually
`/boot/fiwix`, with the map beside it.

For the two-partition layout, keep the same shell open and run:

```sh
boot=$(mktemp -d)
root=$(mktemp -d)
sudo mount "$loop"p1 "$boot"
sudo mount "$loop"p2 "$root"
ls -l "$boot/fiwix" "$boot/grub"
```

On the development image the GRUB menu loads `/fiwix` from the first
partition and uses `/dev/hda2` as the root disk. Use the kernel path and
root device that your boot menu already specifies. Install the kernel,
its matching map, and the two playback tools.

```sh
sudo install -m 0644 fiwix "$boot/fiwix"
sudo install -m 0644 System.map.gz "$boot/System.map.gz"
sudo install -D -m 0755 build/book386-tests/bin/ossplay "$root/usr/bin/ossplay"
sudo install -D -m 0755 build/book386-tests/bin/covoxplay "$root/usr/bin/covoxplay"
sudo install -D -m 0644 build/book386-tests/share/audio/c7g-reference.wav \
    "$root/usr/share/audio/book386-reference.wav"
sudo cmp fiwix "$boot/fiwix"
sudo cmp System.map.gz "$boot/System.map.gz"
sudo cmp build/book386-tests/bin/ossplay "$root/usr/bin/ossplay"
```

The included `ossplay` takes raw PCM. Extract it from the project's
synthetic WAV on the host, then copy it into the same image.

```sh
raw=$(mktemp)
python3 - "$raw" <<'PY'
import sys
import wave

with wave.open("build/book386-tests/share/audio/c7g-reference.wav", "rb") as wav:
    assert (wav.getframerate(), wav.getsampwidth(), wav.getnchannels()) == (44100, 2, 2)
    with open(sys.argv[1], "wb") as output:
        output.write(wav.readframes(wav.getnframes()))
PY
sudo install -m 0644 "$raw" "$root/usr/share/audio/book386-reference.raw"
rm -- "$raw"
sync
sudo umount "$root" "$boot"
sudo losetup -d "$loop"
rmdir "$root" "$boot"
printf 'Use this image in 86Box: %s\n' "$image"
```

## Try sound in the Fiwix console

Attach the copied image as the primary IDE master in 86Box. Use the
[386SX and Covox settings in the main README](../README.md#run-in-86box).
The test image used 2,080 cylinders, 16 heads and 63 sectors. Retain the
geometry of your own image. Keep the previous boot image handy.

After boot, run these commands as root **inside FiwixOS**. The first two
commands create the sound devices if needed.

```sh
[ -c /dev/dsp ] || mknod -m 600 /dev/dsp c 14 3
[ -c /dev/mixer ] || mknod -m 600 /dev/mixer c 14 0
ossplay --check
ossplay /usr/share/audio/book386-reference.raw
```

To play a WAV directly with the native Covox tool, run:

```sh
[ -c /dev/covox ] || mknod -m 600 /dev/covox c 241 0
covoxplay -w /usr/share/audio/book386-reference.wav
```

The optional `/dev/dsp1` device uses a higher output rate for inputs
of 22.05 kHz or above. The main console test uses `/dev/dsp`.
See the [C8 results](../tools/book386/audio/C8-RESULTS.md) for the
workloads measured at each rate.
