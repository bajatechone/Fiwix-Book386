# C7G independent timing results

C7F kernel unchanged; 86Box 386SX/40 MHz, 16 MiB. Matched synthetic 16-second PCM/WAV trials. Host sample-clock marker analysis, 10 ms envelope resolution. Guest elapsed time is based on 100 Hz ticks; PIT mode derives those ticks from the audio IRQ stream.

| Mode | Guest audio seconds | Host duration error vs programmed rate | IDE IRQ delta |
|---|---:|---:|---:|
| RTC raw | 16.16 | +1.071% | 1074 |
| RTC live | 17.70 | +12.000% | 5568 |
| RTC window | 16.44 | +3.071% | 5552 |
| PIT raw 8192 | 16.05 | +0.189% | 58 |
| PIT live 8192 | 16.05 | +11.448% | 5552 |
| PIT raw 22050 | 15.98 | +2.069% | 728 |
| PIT live 22050 | 15.98 | +14.596% | 5560 |

All seven guest trials completed, 56/56 host markers identified. Zero reported underruns, short writes, swap I/O errors or swap transfers. RTC window: 4648 read-data windows, 13940 nested IRQs; 74.4% reduction in excess duration relative to standard RTC live. Cache states differ, and host mixer/emulator effects cannot be excluded. PIT guest timing is not independent of its own sample clock. These measurements are not individual IRQ jitter or subjective fidelity. Physical hardware remains unverified.
