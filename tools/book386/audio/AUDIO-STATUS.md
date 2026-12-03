# Book386 audio development status — 2026-12-02

**Work in progress.** C7E is the current guest-regression-tested development baseline, not a stable release. See [C7E results](C7E-RESULTS.md) for the latest measurements. Tests were run
in 86Box with a 40 MHz 386SX, 16 MiB RAM, no hardware FPU, ISA SB16/Nuked OPL3
for FM, and a Covox LPT DAC at 0x278. Physical Book386 validation is pending.

## Implemented

- OPL3 A1–A4: exclusive `/dev/opl3`, native FM register output, MIDI type 0/1,
  original 128-program two-/four-operator FM banks and 47 percussion mappings.
  A1/A2 audible in 86Box; A3/A4 host tested, not fully ear-validated.
- Covox C1–C3: exclusive `/dev/covox` (major 241, minor 0), 8-bit mono PCM,
  optimized assembly IRQ8, 16 KiB queue, bounded full-chunk writes and
  interruptible refill waits instead of spinning.
- C4/C4.1: optional RTC-path sample-gap probe; generic IRQ8 plus tracing
  caused a reboot and is now rejected. The underlying cause is not proven.
- C5: optional PIT channel 0 / IRQ0 sample clock with logical 100 Hz kernel
  ticks, RTC fallback retained. 8–22 kHz validated for sample accounting.
- C6: monotonic producer/consumer queue positions, ordinary PIT hot path
  reduced from 33 to 24 executed instructions; experimental 32/44.1 kHz;
  integer PCM WAV parsing (8/16-bit mono/stereo), integer downmix and bit-depth
  conversion to unsigned 8-bit mono. No sample-rate conversion yet.

The Covox is a CPU-timed resistor-ladder DAC, not a Disney Sound Source FIFO
or a Sound Blaster DSP. No DAC clock, DMA or hardware stereo is assumed.
The practical frequency ceiling on the physical board is not known.
All current audio processing targets i386 integer instructions and does not
require x87 emulation or a physical coprocessor. A 387SX does not directly
speed these paths. Native hardware FPU context switching and exceptions need
separate verification/implementation before claiming safe multitasking with
an installed 387SX.

## Guest results

C3 kerneltest: zero failures. C5: four 30-second playback streams delivered
1,718,010 samples, zero reported queue underruns or short writes; kerneltest
and swap audit passed, no actual paging in that run. A 22 kHz music recording
sounded good to the tester; full-song test manually stopped, not an endurance
pass. C6: four 60-second concurrent streams delivered 3,436,020 samples with
zero reported underruns/short writes, both integer and syscall workload
overlap checks passed at these four rates. The swap audit passed, with 2,748
cumulative page-outs and 2,612 page-ins by the end of the 22 kHz run, zero
I/O errors and zero slot mismatches. This is not a substitute for a deliberate
swap-stress or full C6 regression run.

| PIT rate (Hz) | C5 remaining integer throughput | C6 remaining throughput | C6 quality / stability |
|---:|---:|---:|---|
| 8192 | 79.4% | 85.1% | Conservative operating point |
| 11025 | 72.1% | 80.7% | Poor sound reported despite correct sample counts |
| 16000 | 59.6% | 70.7% | Poor sound reported despite correct sample counts |
| 22050 | ~44.4% | 58.9% | Promising music quality; 22 kHz WAV reference passed |
| 32000 | — | — | Eight-second accounting test passed; concurrent run appeared to freeze and was interrupted with Ctrl+C |
| 44100 | — | — | Severe distortion reported in manual WAV playback; automated test not reached |

Throughput is idle divided by concurrent execution time for a fixed 4M integer
workload, not CPU utilization. C5's 22 kHz result is provisional (combined
workload may have exceeded playback); C6 used longer windows, and baseline
memory pressure differed. Both use guest time, which can lose ticks. These
results are not independent wall-clock measurements. An empty-queue underrun
counter cannot detect missed hardware IRQs, jitter or emulator mixer artifacts.
C6's final kerneltest was not reached after cancellation at 32 kHz.

## C7A–C7E updates

C7A–C7C add fixed-point WAV resampling, optional dither/volume, recovery watchdogs, optimized conversion and host audio analysis. C7D adds kernel synchronization fixes and diagnostics. C7E prevents excessive swap churn during ordinary file operations while retaining paging under genuine memory pressure. All seven guest phases passed, including three full 8192 Hz streams; live RTC was 13.7% longer than nominal by guest timing. PIT timing requires independent verification. See [C7E results](C7E-RESULTS.md) and [validation tools](c7-validation/README.md).

## Recommended use now

Use RTC 8192 Hz as a conservative operating mode. PIT 22050 Hz is an optional
higher-quality experimental mode. The other rates remain available; do not
run 32/44.1 kHz unattended or on an irreplaceable disk image. C7E implements resampling and watchdog recovery, but no automatic clock fallback. Keep a C7E image for rollback.

## Roadmap (not implemented)

- C7F (remaining C7 work): investigate timing and audible quality at 11/16 kHz; compare identical
  excerpts against known DOS Covox playback and the host, measure external
  clock drift, investigate 32 kHz starvation, reliable cancellation and timer
  restoration, lower-cost interrupt/IDE/swap paths, fixed-point resampling
  with anti-aliasing and optional dithering, conservative output profiles,
  short automated tests with higher-rate stress opt-in, local MP3/WAV import.
- C8: OSS-compatible `/dev/dsp` and `/dev/mixer`, format negotiation and volume.
- C9: fixed-point MP3 decoding (real-time feasibility on 386SX not established).
- C10: integer tracker playback (MOD, possibly S3M).
- C11: sample-based MIDI/wavetable synthesis with limited polyphony.
- C12: integrated audio release with physical Book386 testing and documentation.
- Separately: native 387SX context isolation and exceptions, networking under
  swap pressure, RAM/swap exhaustion, additional peripherals and a complete
  independently installable Unix-like operating system.

User-provided music and disk images are not distributed. See [COVOX.md](COVOX.md)
for milestone implementation details and [validation tools](covox-validation/README.md)
for the C6 benchmark scripts.
