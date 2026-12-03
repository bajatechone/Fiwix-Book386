# C7F validation — 2026-12-02

Environment: 86Box, 40 MHz 386SX, 16 MiB, software FPU, IDE PIO, Covox DAC. All four guest phases passed. This is functional validation, not proof of real-time fidelity.

| 24-second trial | Samples played | Underruns | Guest clock duration | Host marker duration error |
|---|---:|---:|---:|---:|
| RTC raw 8192 | 196608 | 0 | 24.23 s | +0.886% |
| RTC live WAV 8192 | 196608 | 0 | 26.69 s | inconclusive |
| RTC live WAV with PIO windows | 196608 | 0 | 24.66 s | +2.905% |
| PIT live WAV 8192 | 196608 | 0 | 24.07 s | inconclusive |
| PIT live WAV 22050 | 529200 | 0 | 23.97 s | inconclusive |

PIO windows: 7,400, nested RTC IRQs: 22,196. Excess guest duration fell from 2.69 s to 0.66 s in these sequential trials; cache state was not controlled. PIT-derived guest ticks are not independent timing evidence. The 240.006-second host capture recovered only two complete marker trains; median marker correlations were 0.963 and 0.515 respectively. Incomplete trains do not establish the cause or degree of distortion.

Full 44.1 kHz stereo WAV -> 22.05 kHz mono PIT: 13,074,768 input frames, 6,537,384 output samples, zero underruns/short writes, guest elapsed 296.480 s, zero swap page-outs/ins. During a separate 90-second PCM/16 MiB memory-pressure run, 737,280 samples played with zero underruns; every memory byte verified, 2,814 page-outs and 1,394 page-ins by phase completion, zero I/O errors and slot mismatches. General kernel, x87, filesystem, RTC/PIT watchdog and device lifecycle checks passed. No additional IDE timeouts in these runs.

Host build logs: [kernel checks](c7f-validation/KERNEL-CHECK.txt), [package tests](c7f-validation/HOST-TESTS.txt). Guest capture and test data are summarized here; private music, full logs and disk images are not redistributed. Physical hardware, independent PIT timing and audible fidelity remain unverified.
