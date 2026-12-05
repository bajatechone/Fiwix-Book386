# C8 OSS playback results

## C8 on the main branch

The tested C8 build adds a faster conversion from 44.1 kHz signed
16-bit stereo to 8,192 Hz unsigned mono at full mixer volume. It
produces the same output bytes as the original conversion. Other
supported PCM formats use the existing converter.

The December 5, 2026 tests used stock 86Box, an AAEON SBC-350A, a
40 MHz 386SX with no math coprocessor, 16 MiB of RAM, an IDE disk
and the Covox device at `0x278`. The runs used copies of the C7K
fixture image with networking disabled. One boot
compared memory-fed playback with a preconverted control. A separate
boot streamed the synthetic WAV directly from disk. Each playback
ran with a concurrent cold disk checksum and the same integer job.

| Input to `/dev/dsp` | Output samples | Underruns | Emulated duration error | Integer job |
| --- | ---: | ---: | ---: | ---: |
| Preconverted mono from memory | 131,072 | 0 | +0.714% | 18.029 s |
| 44.1 kHz stereo from memory | 131,072 | 0 | +0.643% | 20.181 s |
| 44.1 kHz stereo WAV from cold disk | 131,072 | 0 | +0.714% | 22.320 s |

The earlier memory-fed preview comparison reported 34,956 underruns
and a 25.052 s integer job with live stereo conversion. The new
memory-fed test used the same audio, output batch sizes and
background jobs. The cold-file boot also read the source WAV from
disk. It began with a different amount of free memory, so its
integer job time describes that workload.

Both boots passed disk CRC and the swap audit and recorded zero
page-ins and page-outs. Each mixer measurement accepted eight markers.
The timing came from the emulator mixer on its cycle clock with a null
audio backend. The cold-WAV test used a test build of `ossplay`
with the existing WAV reader. The included `ossplay` uses raw
PCM as shown in the [image guide](../../../docs/book386-image.md).

The i386 build, instruction audit, guest tool build, and full host
regression suite passed, including 36 OSS rate and format tests.
The new converter matched all 131,072 reference bytes with regular
blocks and fragmented writes. Fragmented gain changes also matched
the original converter. The fast path adds 740 bytes of linked text
and uses the existing stream state.

For the main-branch update, a fresh build matched the measured kernel
apart from its build timestamp, and the host checks passed again.
The kernel, map, players and synthetic samples were also installed
and read back from an offline copy of the public C6 starter image.
The two filesystems passed their checks. Its GRUB menu and disk
layout were preserved.

The original preview base was
`3c8f0f0c37cdec061e8dcc177654e7d46d8360f6`. The kernel used for
the two successful boots had SHA-256
`46267e72c115afecd602703dc82b73570c07dd7df9a6a24184eb8c0e7e8bc1ac`.

The console tests cover the supplied player and the 8,192 Hz output
under the measured loads. Third-party OSS applications and physical
Book386 boot, sound and timing remain open. X is deferred.

## First C8 preview on December 4, 2026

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
The default mode failed the combined workload in that preview. The two modes
had different storage workloads because the RTC phase also ran the
disk CRC reader.

The 22.05 kHz timing result uses the emulator mixer and cycle clock.
The guest passed OSS format and mixer controls, split writes,
nonblocking queue handling, native Covox playback, disk CRC, and
byte-for-byte 16 MiB paging with a passing swap audit. The full host
regression suite passed, including 36 OSS PCM conversion cases and
the i386 instruction audit. Linked kernel sections grew by 6,600 bytes
from C7P. The conversion uses the existing 16 KiB Covox queue.
