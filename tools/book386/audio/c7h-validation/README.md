# C7H — experimental audio IRQ0 latency correction

C7H changes the kernel. Keep your C7G/C7F boot image as rollback. C7H is the functionally validated baseline; all nine timing trials and extended guest tests passed. See [results](../C7H-RESULTS.md) for remaining timing errors. C7G demonstrated that live WAV processing is associated with substantial host-clock drift, and that the RTC-only ATA read-data interrupt window reduces it. The new `covoxplay -p -i` mode extends that limited window to PIT playback while keeping scheduling and general interrupt processing outside it. See CHANGELOG.md, KERNEL-CHECK.txt and HOST-TESTS.txt. No private media are distributed.

## Install

Power off 86Box. On Pop!_OS:

```sh
cd ~/Downloads
unzip -o fiwix-covox-c7h.zip
sudo bash fiwix-covox-c7h/install.sh FiwixOS-COVOX-C7G.img FiwixOS-COVOX-C7H.img
```

The installer checks the exact C7F kernel hash and label (unchanged in C7G), copies the input, installs the new kernel/map/player/tests, generates matched synthetic fixtures, and writes the new C7H label. It does not touch the original image or swap disk. Keep the same 386SX 40 MHz, 16 MiB RAM, Covox DAC 0x278, IDE and swap setup. It also accepts the original C7F image if C7G is unavailable. The installer has not been runtime tested here.

## Timing capture

On Pop!_OS, start this capture, then switch immediately to Fiwix:

```sh
cd ~/Downloads
bash fiwix-covox-c7h/capture-host.sh covox-c7h-capture.wav
```

As root in Fiwix:

```sh
covoxhtest
```

Nine 16-second trials: rtc-raw, rtc-live, rtc-window, pit-raw, pit-live, pit22-raw, pit22-live, pit-window, pit22-window. Last two use `-p -i` on the two sample rates. The first seven preserve the comparison modes. Host capture defaults to 330 seconds; don't pause the guest until it completes. Mute other host audio. Host dependencies remain `python3-numpy python3-scipy ffmpeg pulseaudio-utils`. An isolated test is possible by using a mode name as the second capture script argument and first guest command argument. Use a new capture filename. The analyzer measures marker envelope timing at 10 ms resolution, rejects incomplete/ambiguous trains, and does not measure per-sample jitter or sound quality. Timing goals apply to optimized modes, not unmodified controls. No claim that the targets have been reached yet.

## Endurance, integrity and regression (after capture)

```sh
covoxhvalidate
```

This runs a complete local 22 kHz WAV (requires existing C7F/C7G private music and c7d-manifest), known CRC32 disk read alongside 90 seconds PCM, 16 MiB memory pressure with another PCM stream, kerneltest, RTC/PIT watchdogs, RTC/PIT lifecycle. Stops at first error. During a suspected stall, use `sysdiag --flush` on tty2 or Ctrl+Alt+G/H. Timing trials are separate from stress testing. The optional runner has been syntax-checked, not guest-validated.

## Retrieve

Pause 86Box, then on Pop!_OS:

```sh
cd ~/Downloads
sudo bash fiwix-covox-c7h/collect-live.sh FiwixOS-COVOX-C7H.img > covox-c7h-results.txt
```

Resume afterward. Send `covox-c7h-results.txt` and `covox-c7h-capture.wav.analysis.txt`. Use collect.sh for powered-off image extraction. Existing sysdiag remains installed. Keep local WAV capture in case isolated re-analysis is needed.

## Development notes

The kernel was reconstructed from the archived baseline, A1 and cumulative C6 patches, and C7F source overlay, then modified and built locally. `src/` is a source overlay, not a standalone complete repository; use a C7F source checkout and the changed files (see CHANGELOG). `make check` includes the new PIC and PIT mocked assembly tests. The separate `check.sh PATH_TO_BOOK386_TOOLS` verifies the matched fixtures and host timing/runner simulations. No new native FPU instructions or requirement. C7H does not recover interrupts that were never delivered, cannot distinguish emulator slowdown from IRQ coalescing, and does not guarantee actual hardware behavior. The old non-window control modes are retained. Experimental nested PIT windows are not default.
