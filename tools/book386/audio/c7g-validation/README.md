# C7G — independent audio timing diagnostics

Experimental tooling revision on the exact C7F kernel. No interrupt-handler, paging, playback algorithm or kernel binary change. C7F remains the functionally validated baseline. C7G completed all seven guest and host marker-train tests. See [C7G results](../C7G-RESULTS.md); physical hardware validation remains pending.

## Changes

- Identical synthetic 44.1 kHz stereo PCM source for all trials. Raw reference files at 8192 and 22050 Hz are byte-verified against the actual C7F resampler. Each live mode uses a separate identical WAV file to avoid reusing its predecessor's exact cached inode (this does not guarantee equal cache conditions).
- Seven 16-second trials: RTC raw/live/window, PIT raw/live at 8192, PIT raw/live at 22050. Eight 0.5-second two-tone markers separated by silence. Envelope-based host analysis tolerates distortion better than a chirp template. It measures host sample time at 10 ms resolution, not individual IRQ latency or subjective fidelity.
- All-mode capture requires exactly seven separated trains in the expected order; incomplete/ambiguous captures are inconclusive. Isolated mode recording is available when automatic matching fails. The same synthetic signal is used across modes, so unrelated host audio must be muted. A missing nested IRQ counter marks the RTC window trial inconclusive even if sample accounting passes.
- Guest logs record sample accounting, memory, interrupts and swap audits. Existing C7F diagnostic tools remain installed. No private audio is shipped.

## Install into a clone

Power off 86Box, then on Pop!_OS:

```sh
cd ~/Downloads
unzip -o fiwix-covox-c7g.zip
sudo bash fiwix-covox-c7g/install.sh FiwixOS-COVOX-C7F.img FiwixOS-COVOX-C7G.img
```

The installer checks the exact C7F kernel hash and label, creates a new image, installs the guest test and generates fixtures. It never modifies the original disk or swap disk. The kernel and build label intentionally remain C7F. Boot the new image with the same hardware configuration. The installer is syntax-checked; a live mount/install was not exercised here.

## Capture and run

Host: `sudo apt install python3-numpy python3-scipy ffmpeg pulseaudio-utils` if needed.

```sh
cd ~/Downloads
bash fiwix-covox-c7g/capture-host.sh covox-c7g-capture.wav
```

Immediately in Fiwix as root: `covoxgtest`. The host records 240 seconds. No pause until capture completes. If a mode is inconclusive, record it separately (45 seconds by default), e.g. host `bash fiwix-covox-c7g/capture-host.sh rtc-live.wav rtc-live`, then guest `covoxgtest rtc-live`. Other modes: `rtc-raw`, `rtc-window`, `pit-raw`, `pit-live`, `pit22-raw`, `pit22-live`. To repeat an A/B trial with cold cache, reboot before each isolated mode; do not assume identical emulator scheduling. `COVOX_MONITOR` can override the host monitor source. Host analyzer exits 2 for inconclusive results but still saves the report. Keep the original capture locally for re-analysis.

## Collect

Pause 86Box and run:

```sh
cd ~/Downloads
sudo bash fiwix-covox-c7g/collect-live.sh FiwixOS-COVOX-C7G.img > covox-c7g-results.txt
```

Upload `covox-c7g-results.txt` and `covox-c7g-capture.wav.analysis.txt` (plus individual mode reports if applicable). Use `collect.sh` instead for a powered-off guest. Existing `sysdiag --flush` remains available.

## Build log and limitations

See `HOST-TESTS.txt` for actual host test output. No new kernel was compiled. Matched raw samples were compared with the C7F player under ASan/UBSan; synthetic drift, clipped/noisy signals, missing/extra trains and guest runner guards were exercised. The seven-mode emulator capture completed successfully; an independent installer runtime test was not performed in the build environment. The independent PIT channel 2 instrumentation and further hot-path modifications are deferred until the new host measurements establish where the timing fault lies. This avoids altering the clock used by unrelated speaker/diagnostic functions before the measurement problem is resolved.
