# Book386 audio status

Current functionally validated baseline: C7F (86Box). Physical hardware and sound fidelity are not yet verified.

OPL3 A1–A4: `/dev/opl3`, MIDI 0/1, original GM-style 128-program two-/four-operator FM banks, 47 percussion mappings, dynamic voice allocation. Covox C1–C7F: `/dev/covox`, unsigned 8-bit mono PCM, 16 KiB queue, RTC/PIT assembly paths, fixed-point PCM WAV resampling, optional dither and volume, watchdog recovery, optional RTC-only ATA PIO windows. No FPU required. The DAC is not a Sound Blaster DSP; no DMA or hardware stereo is assumed.

Full-song 8192 and 22050 Hz playback and concurrent 16 MiB memory-pressure tests completed with zero reported underruns. Host timing remains incomplete; 32/44.1 kHz modes are experimental. Use RTC 8192 conservatively, or PIT 22050 experimentally. Keep a known working image; `-i` remains opt-in.

- [C7E results](C7E-RESULTS.md)
- [C7F results](C7F-RESULTS.md)
- [C7F test guide](c7f-validation/README.md)
- [Driver notes](COVOX.md)

Experimental [C7G timing tools](c7g-validation/README.md) are now available; host-tested, guest validation pending, C7F kernel unchanged.

Next: C7G independent timing investigation, C8 OSS PCM/mixer, C9 fixed-point MP3 feasibility, C10 trackers, C11 software wavetable, C12 integrated audio. Native 387SX, USB, other peripherals and an independently installable distribution are separate workstreams.
