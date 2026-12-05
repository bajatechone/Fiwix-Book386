# C8 OSS playback preview results

C8 is based on C7P commit
`1b398ed1db1c58e3c849fe3e01d8bc947ab968d4`. The December 4, 2026 tests
used stock 86Box with a 40 MHz 386SX interpreter, 16 MiB of RAM, the
Covox LPT DAC, and a fresh copy of the C7K synthetic audio fixture.
Both OSS phases sent 44.1 kHz signed 16-bit stereo PCM to the app-facing
device.

| Output mode | Concurrent work | Samples played | Underrun samples | Mixer timing |
| --- | --- | ---: | ---: | --- |
| `/dev/dsp`, 8,192 Hz RTC | Integer workload and disk CRC reader | 131,072 | 84,183 | Rejected for irregular marker spacing |
| `/dev/dsp1`, 22.05 kHz PIT | Integer workload | 352,800 | 0 | Eight valid markers, +0.710% on the emulated clock |

These figures describe the final boot. The first boot reported 121,139
underrun samples in the default mode. Priming half the existing DAC
queue and accepting larger input batches reduced queue starvation.
The default mode still failed the combined workload. The two modes
had different storage workloads because the RTC phase also ran the
disk CRC reader.

The 22.05 kHz timing result uses the emulator mixer and cycle clock.
The guest passed OSS format and mixer controls, split writes,
nonblocking queue handling, native Covox playback, disk CRC, and
byte-for-byte 16 MiB paging with a passing swap audit. The full host
regression suite passed, including 36 OSS PCM conversion cases and
the i386 instruction audit. Linked kernel sections grew by 6,600 bytes
from C7P. The conversion uses the existing 16 KiB Covox queue.

The preview is intended for local evaluation. Independent stock audio
capture timing, X responsiveness and physical Book386 tests remain
open. The next driver diagnosis is to measure the intervals between
producer writes and queue-empty events with matched disk and CPU
loads.

[Build and playback instructions](c8-validation/README.md)
