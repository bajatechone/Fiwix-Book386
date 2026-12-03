# C7H validation (86Box)
Nine of nine host marker trains and guest playback tests completed. Host duration error relative to programmed rate: RTC raw +1.071%, live +11.929%, window +3.286%; PIT 8192 raw +0.118%, live +11.519%, window +2.470%; PIT 22050 raw +2.069%, live +14.596%, window +7.509%. Timing targets for live modes remain unmet.

Full-song 22050 Hz: 6537384 samples, zero underruns, 101992 read windows, 889171 nested IRQs, 18762 deferred tick-due entries. Concurrent CRC of 2822444-byte synthetic fixture verified (2245119540). 16 MiB memory pressure verified all bytes, 2814 page-outs and 1395 page-ins during pressure, no swap errors. Kernel regression, x87, watchdog and lifecycle all passed. No additional ATA timeouts. Extended suite finished with zero failures.

Guest PIT time is derived from delivered IRQ0 events, not independent wall time. Envelope timing does not establish per-sample jitter or subjective fidelity. Physical hardware pending.