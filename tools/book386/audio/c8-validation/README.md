# C8 OSS playback

C8 adds single-stream playback for unsigned 8-bit and signed little-endian
16-bit PCM, mono or stereo, at input rates from 8,000 through 48,000 Hz.
The app negotiates its input format and rate through the standard playback
ioctls. A PCM mixer control applies gain to new writes.

On a cloned Book386 installation, install the C8 kernel and System.map
using the existing bootloader and copy the built `ossplay` utility to
`/usr/bin`. Create the device nodes as root if needed.

```sh
mknod -m 600 /dev/dsp c 14 3
mknod -m 600 /dev/mixer c 14 0
mknod -m 600 /dev/dsp1 c 14 19
ossplay --check
```

The primary DSP uses the RTC at 8,192 Hz. The optional secondary DSP
uses the PIT at nominal 22,050 Hz for 22,050 Hz and higher input rates.
Both share the same queue and exclusive access with `/dev/covox`.
Device node permissions govern OSS access.

Bulk playback primes half of the existing DAC buffer. Short clips start
on POST, drain, or shortly after the last write. The OSS writer accepts
up to 16 KiB of source PCM per call when it fits the bounded DAC batch.

To test playback, generate raw stereo PCM from an audio file on the host
and copy the result to the guest.

```sh
ffmpeg -i input.wav -ac 2 -ar 44100 -f s16le c8.raw
```

```sh
ossplay c8.raw
ossplay c8.raw /dev/dsp1
```

The `c8-run` script runs the consolidated development validation when
the verified C7K fixture and scratch swap device are present. It uses
identical raw input in separate `c8-RTC.raw` and `c8-PIT.raw` files
in `/usr/share/audio` and logs to `/var/tmp/c8-results.log`.
