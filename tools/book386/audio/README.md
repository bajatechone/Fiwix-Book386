# Book386 OPL3 A1–A4

Native YMF262 FM audio, integrated with V047. `make check` runs the kernel
OPL3 mock and user-space MIDI tests; `make book386-tests` builds `opltest`,
`midiplay` and original GM audition MIDI files. See the root README for
installation. A1/A2 audible playback was reported working in 86Box with SB16
and Nuked OPL3; AdLib Gold was silent. A3/A4 are host-tested, not hardware-
validated. Physical Book386 validation is pending.

See [Audio status](AUDIO-STATUS.md) for the current PCM and OSS test results.

## ABI

`/dev/opl3` is a private character device (major 240 minor 0), root-only on
open and exclusive per open file description. A write is 1–64 three-byte
records: register low byte, bank (0 or 1), value. Invalid batches are rejected
before hardware writes. Timer/control registers are reserved by the kernel;
four-op routing and rhythm are allowed. `ioctl(0x4f01, 0)` resets/mutes the
chip; last close resets operators and key state. Privileged raw I/O can bypass
this driver; do not use another raw OPL program concurrently. This is not OSS.

## MIDI player

A4 is the cumulative A2–A4 source: SMF type 0/1, 100 Hz absolute timing,
18 hardware channels, 128 two-op programs, 128 experimental four-op variants
and 47 percussion mappings. The four-op variants use all six legal pairs
(0+3, 1+4, 2+5, 9+12, 10+13, 11+14) and all four algorithms. Balanced mode
allows up to four four-op notes; `--max-4op` allows six, `--2op` disables
pairing. Drums remain two-op. Free slots fall back to two-op when needed;
release tails may be truncated and active notes stolen if saturated.

Host tests cover MIDI parsing/timing, malformed data, voice allocation,
controller changes, all programs, all legal pairs, and 50,000 deterministic
mixed voice operations. Generated auditions contain no third-party music.
Run additional local MIDI fixtures with:

```sh
bash tools/book386/audio/tests/run.sh /path/to/song.mid
python3 tools/book386/audio/tools/make-four-bank.py
```

Instrument timbres are original FM approximations, not professionally tuned
or sample-based. The separate [Covox PCM driver](COVOX.md) also supports
OSS PCM playback.
See BANK.md for patch details.
