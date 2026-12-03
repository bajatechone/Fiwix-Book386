# C7I — experimental expanded ATA windows

Parent: C7H. C7I is a local host-tested build, not integrated into the validated branch kernel yet.

- Add opt-in level 2 (`covoxplay -a`), extending leaf audio IRQ windows to ATA drive-selection polling and read-completion status/data. Preserve level 1 (`-i`) and default behavior.
- Expanded PIT mode masks the master cascade and leaves the slave PIC mask untouched. Close all windows before error reporting, next-sector dispatch and queue processing. Drive selection is shared with write-command setup; actual write-data transfers are unchanged.
- Add expanded-window/IRQ counters, per-open reset, paired RTC/PIT live timing trials, prewarmed 8192/22050 live and 22050 raw controls, IDE IRQ delta logs, installer verification of installed test utilities.
- Preserve existing deferred PIT logical timer path, cache policy and integer resampling. No frequency compensation or generic nested scheduling.

Host: kernel build, make check, i386 audit, driver and PIT mock tests, extracted ATA scope tests (success, error, timeout, continuation, disabled), matched PCM bytes, nine-mode capture/runner simulations and shell syntax checks pass. Installer and extended guest runner not exercised on a real image in the build environment. No physical or 86Box C7I timing results yet; independent hardware clock instrumentation, write-data windows, read-ahead and further resampler assembly optimization remain deferred.
