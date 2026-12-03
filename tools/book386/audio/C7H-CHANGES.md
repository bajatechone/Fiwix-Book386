# C7H — experimental PIT interrupt windows

Parent: functionally validated C7F kernel; C7G timing diagnostics. Integrated and functionally validated in 86Box; see [C7H results](C7H-RESULTS.md). 

- Extend opt-in ATA PIO read-data windows to fast PIT playback (`covoxplay -p -i`), preserving PIC masks, rejecting masked/IF-enabled and inactive/ARM/TAIL paths, and admitting only the selected leaf interrupt.
- Defer due logical timer ticks during nested IRQ0 by retaining oscillator debt. Retire due ticks on subsequent safe IRQ0 entries and restore the standard timer after debt is below one logical tick. No generic scheduler invocation inside the restricted window.
- Report nested IRQs and deferred tick-due entries; the latter is not a count of missed IRQs.
- Preserve C7E cache policy, RTC default, prior RTC window mode and integer resampling. Add nine-mode timing comparison, CRC verification during playback, full-song 22 kHz, real 16 MiB paging pressure and regression suite.

Host kernel build and make check passed, including PIC/IF guards, mocked multi-tick debt and restoration; i386 mock fixtures compiled and executed with x86-64 wrappers and mocked I/O (native ELF32 execution unavailable). Matched PCM byte checks, nine synthetic timing trials and timing-runner simulations passed. Installer and optional endurance runner syntax-checked, not runtime validated.

All nine C7H timing trials and the extended guest suite completed without reported failures; see [results](C7H-RESULTS.md). No change to ATA command/poll/write paths, no general read-ahead, no PIT channel 2 instrumentation, no missed-IRQ rate compensation. Timing targets for optimized modes remain engineering targets. Physical Book386 behavior remains unknown.
