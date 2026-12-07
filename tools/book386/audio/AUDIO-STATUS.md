# Book386 audio status

The `book386` branch includes OSS PCM playback through `/dev/dsp` and PCM gain control through `/dev/mixer`. The default Covox output is 8,192 Hz. In 86Box, the console test player streamed a 44.1 kHz stereo WAV from disk with concurrent disk and CPU load; all 131,072 converted samples played without underruns. Compatibility with more OSS applications and playback under root-disk swap pressure remain open. [OSS playback results](C8-RESULTS.md) · [Build and boot](../../../README.md#build-on-linux)

## Earlier audio milestones

C7P passed the i386 host regression and targeted guest CRC, playback and paging checks in 86Box. The valid stock 86Box recordings measured +0.495% warm and +2.213% cold. The cold target was below 2%. [C7P results](C7P-RESULTS.md).

OPL3 A1–A4 provides `/dev/opl3`, MIDI type 0/1 playback, original 128-program FM banks, 47 percussion mappings and dynamic voice allocation. Covox C1–C7P provides `/dev/covox`, unsigned 8-bit mono PCM, a 16 KiB queue, RTC and PIT playback, fixed-point WAV resampling, optional dither and volume, and watchdog recovery. C7P also includes optional WAV read-ahead, compact IDE windows and fixed deadlines for primary IDE paired reads.

Full-song 8192 and 22050 Hz playback and concurrent 16 MiB memory-pressure tests completed with zero reported underruns. C7G completed all seven independent host timing trials: raw PCM is more accurate than live WAV, and RTC read windows reduce duration error. 32/44.1 kHz modes are experimental. Use RTC 8192 conservatively, or PIT 22050 experimentally. Keep a known working image; `-i` remains opt-in.

- [C7E results](C7E-RESULTS.md)
- [C7F results](C7F-RESULTS.md)
- [C7F test guide](c7f-validation/README.md)
- [Driver notes](COVOX.md)

[C7G timing tools](c7g-validation/README.md) completed all seven guest and host trials on the unchanged C7F kernel. See [results](C7G-RESULTS.md). [C7H](C7H-RESULTS.md) passed the nine-mode timing suite, full-song 22050 Hz, CRC and swap pressure; independent timing targets remain unmet.

[C7I](C7I-RESULTS.md) passed its nine guest modes and extended suite. The [development changelog](../../../CHANGELOG.md) lists the changes from C7I through C7P.
