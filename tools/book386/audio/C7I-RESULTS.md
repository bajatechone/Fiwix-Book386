# C7I validation in 86Box

The guest completed all nine playback modes and the extended suite with zero
failures. Full 22.05 kHz playback delivered 6,537,384 samples with zero underruns
and 1,242,517 nested IRQs. Concurrent disk CRC32 passed. The paging trial verified
every byte of 16 MiB, with 2,814 page-outs and 1,390 page-ins at the pressure
checkpoint. Later snapshots read 1,392 page-ins. The reported kernel footprint
was 1,228 KiB.

The independent 48 kHz host capture contained nine complete eight-marker trains.
A two-marker train began about 28 seconds after the ninth train finished.
The recovered analysis provisionally excluded that trailing train. Envelope
timing has 10 ms resolution.

| Playback mode | Duration error | Target | IDE IRQ delta |
| --- | ---: | ---: | ---: |
| RTC 8192 expanded | +0.929% | <1% | 5,568 |
| PIT 8192 expanded | +0.189% | <1% | 5,586 |
| PIT 22050 expanded | +6.149% | <2% | 5,552 |
| PIT 22050 cached live | +0.065% | — | 32 |
| PIT 22050 cached raw | +0.208% | — | 24 |

IDE IRQ deltas include playback and logging. The warm-cache results point to
storage activity as a contributor to the timing gap. Emulator scheduling and
physical hardware timing still need separate measurements. The tested guest
reported sector PIO fallback for both drives after attempting ATA multiple mode.
