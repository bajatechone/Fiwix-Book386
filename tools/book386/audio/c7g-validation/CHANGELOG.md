# C7G build changes

Parent kernel: C7F, SHA-256 `5cd4198889382f4676c3efff58275a5791414cc41473f8e9a651023f17f49fb2` (unchanged).

- Add matched raw/live synthetic fixtures and byte verification at 8192 and 22050 Hz.
- Expand the test matrix from five to seven modes; compare raw and live PCM at both PIT rates.
- Replace chirp template matching with band-limited energy-envelope detection; reject incomplete trains and support isolated mode capture.
- Add per-stage accounting, swap-audit, IRQ-window evidence, clone installer and live collector.
- Add reproducible analyzer and runner host tests; record actual host test output in HOST-TESTS.txt.
- Defer additional kernel IRQ changes, PIT channel 2 instrumentation, and OSS until independent timing results are available.

Status: host tests, all seven guest trials and all seven host marker trains pass. [Timing results](../C7G-RESULTS.md). Physical Book386 validation pending. The installer was syntax-checked, not exercised with an actual VM image in this environment.
