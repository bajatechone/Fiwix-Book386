# C7H — experimental PIT interrupt windows

Parent: validated C7F kernel, C7G independent timing fixtures. C7G recovered 7/7 host marker trains and all seven guest tests passed. Live WAV host drift was +12.00% RTC, +3.071% RTC with read windows, +11.448% PIT 8192 and +14.596% PIT 22050. No queue underruns or swap errors. These are baseline measurements, not C7H results.

- Extend the opt-in `-i` ATA PIO read-data window to fast IRQ0/PIT playback (`-p -i`). Preserve PIC masks, reject masked IRQ0, IF-enabled callers, inactive/ARM/TAIL and generic RTC paths. Restrict nested hardware interrupts to the selected audio leaf only.
- When a PIT logical tick becomes due inside a read-data window, retain oscillator debt rather than entering generic IRQ0. On subsequent non-window IRQ0 entries retire one due tick at a time. Restore the normal PIT only after debt falls below one logical tick. Ordinary non-due sample path remains unchanged.
- Add scalar ioctl and player output for PIT window IRQs and tick-due nested entries. Deferred-entry count is not an exact count of logical ticks or missed IRQs.
- Maintain the C7E cache policy, RTC default, C7F RTC window option and existing PCM resampler. No guessed frequency compensation. Normal RTC/PIT modes remain controls, not new optimized modes.
- Add nine matched 16-second timing trials (seven C7G controls and two new PIT-window modes); host capture 330 s, per-mode fallback, strict nested-window evidence, independent PCM fixture byte verification.
- Add optional full 22 kHz playback with PIT windows, concurrent known CRC read, real 16 MiB paging pressure, kernel regression and both clock recovery/lifecycle tests.

Host: reconstructed source build and `make check` passed; i386/ELF audit, driver mask/IF guards, mocked assembly including multi-tick debt and tail restoration, byte-matched fixtures, nine synthetic drift trials and timing-runner simulations passed. Native ELF32 mock execution unavailable here; instruction fixtures compiled as i386 and executed with x86-64 wrappers and mocked I/O. Optional validation script and installer syntax-checked, not executed on an actual image. Existing RWX load-segment warning retained. No physical Book386 or C7H 86Box runtime evidence yet. No absolute timing correction, PIT channel 2 instrumentation, general read-ahead or ATA command/poll/write-path changes in this revision.
