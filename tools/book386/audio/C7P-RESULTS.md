# C7P validation in 86Box

C7P passed the i386 build, host regression tests and targeted guest
checks for disk CRC, audio playback and paging. The stock 86Box warm
capture passed at **+0.495%**. The valid cold capture measured
**+2.213%**, 0.213 percentage points above the 2% target.

## Cold playback on the emulated clock

The timing trials used the same synthetic C7K WAV, a 40 MHz 386SX with
16 MiB of RAM and PIT divisor 54. The cold run played directly from the
guest disk using compact PIT playback and WAV read-ahead. Timing error
is relative to the programmed PIT rate.

| Revision | Emulated timing error | PIT requests cleared before service |
| --- | ---: | ---: |
| C7K | +4.928% | 17,203 |
| C7N | +4.161% | 14,657 |
| C7O | +2.412% | 8,305 |
| C7P | +1.780% | 6,207 |

C7P played 352,800 PCM samples with zero underruns. The trace recorded
5,192 deferred IDE sector completions and zero paired-sector timeouts.
The guest IDE IRQ count increased by 5,632 in both the C7O and C7P runs,
including concurrent guest activity.

## Independent host recording

The host recorded audio at 48 kHz from stock 86Box. The warm run
pre-read the WAV into the guest cache. The cold run started after a fresh
boot. Both modes used the same WAV and player settings.

| Trial | Host duration error | Marker check |
| --- | ---: | --- |
| Warm control | +0.495% | Eight valid markers |
| First cold capture | Inconclusive | Irregular spacing |
| Cold repeat on a fresh copy | +2.213% | Eight valid markers |

The guest played every sample with zero underruns in all three recorded
runs and passed its swap audit. The wider 86Box cold timing target and
physical Book386 validation remain open.

## Disk and memory integrity

- **Endurance playback** delivered 1,411,200 samples over a nominal 64
  seconds with zero underruns.
- **Concurrent disk read** matched the expected length of 2,822,444 bytes
  and CRC32 of 2245119540 while audio played.
- **Paging under audio load** verified every byte of a 16 MiB allocation.
  The run recorded 2,686 page-outs and 1,353 page-ins. Concurrent audio
  delivered 737,280 samples with zero underruns, and the final swap audit
  passed.

Host regressions exercised deadline rollover, a disk interrupt arriving
at timeout, recovery of ready sectors after missed interrupts, and
single-sector fallback after a command abort.
