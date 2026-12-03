# C7E — validated development baseline (2026-12-02)

Target: 86Box, 386SX/40 MHz, 16 MiB, no hardware FPU, ISA IDE and 64 MiB marked swap scratch disk. Physical Book386 remains untested.

## Changes since C6

- C7A: integer WAV sample-rate conversion with box filtering, optional dither and volume, conservative 8192 Hz output and explicit high-rate opt-in.
- C7B: coalesced writes, optimized conversion, grouped read wakeup fix, RTC/PIT producer-starvation watchdog and reopen recovery.
- C7C: specialized conversion loops, fragmented-input correction, endurance and host capture tests.
- C7D: resource/page wait synchronization, grouped I/O error handling, failed read invalidation, IDE instrumentation, `/proc/c7diag`, emergency keyboard snapshot and Covox abort.
- C7E: clean-buffer-first reclamation and soft 50% buffer-cache budget, prefer reuse above budget, reclamation counters and `sysdiag`.

## Guest verification

All seven C7E phases passed: 52,299,116-byte WAV CRC32/length verification (237.269 s), full offline 44.1 kHz stereo PCM16 to 8192 Hz mono conversion (178.034 s; 13,074,768 input frames, 2,428,764 output samples), concurrent file verification and 16 MiB memory-pressure allocation with every byte verified, general kernel regression, full preconverted PCM RTC, full live WAV RTC, full live WAV PIT. Ordinary read and offline decode each recorded zero page-ins and page-outs. After genuine pressure: 3,786 page-outs, 2,301 page-ins, 737 clean reclaim passes, 14,529 cumulative reclaimed frames, 605 avoided-swap events, zero swap I/O errors and slot mismatches. Buffer cache shrank under pressure; C7D's earlier 58,448 page-outs / 58,337 page-ins were cumulative since boot, not a controlled comparison.

| Full playback, 2,428,764 samples each | Guest elapsed | Queue underruns | Short writes |
| --- | ---: | ---: | ---: |
| Preconverted RTC | 302.19 s | 0 | 0 |
| Live WAV RTC | 337.06 s | 0 | 0 |
| Live WAV PIT | 297.22 s | 0 | 0 |

The nominal source duration is 296.48 s. PIT divisor 146 yields approximately 8172.5 Hz; the PIT guest tick accounting is derived from the audio IRQ and is not an independent measure of wall-clock fidelity. RTC live playback's guest duration is ~13.7% longer than nominal. Zero queue underruns do not prove accurate timing or audible quality. C7C independent capture had 5/5 marker trains but timing errors, particularly 22 kHz (+8.09% duration, up to 254.6 ms interval error). Independent C7E capture, higher-rate endurance, audio with simultaneous swap pressure, physical hardware and native 387SX context isolation remain outstanding. C7F should target IRQ latency and clock fidelity before OSS compatibility. Private recordings, raw user logs and disk images are not published.
