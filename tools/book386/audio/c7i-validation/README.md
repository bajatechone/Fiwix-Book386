# C7I — expanded ATA audio interrupt windows

C7I passed nine guest timing trials and extended validation in 86Box. See [C7I results](../C7I-RESULTS.md). The installer requires the separate C7I release archive with its kernel, checksums, and compiled utilities. Preserves C7H's sample clock, deferred logical timer path, cache-first reclamation and integer WAV resampler. Adds `covoxplay -a` (expanded windows), with `-i` retaining C7H read-data-only windows. With `-p -a`, the master cascade is masked and the slave PIC mask is left unchanged. The new windows cover pure drive-select polling and the read-completion status check plus data transfer. Drive selection is a shared ATA operation, including write-command setup; write data, command dispatch, queue manipulation, timeout callbacks and error reporting are outside the new windows. No changes to clock frequency, storage command semantics or general scheduler nesting.

## Install

Power off 86Box. On Pop!_OS:

```sh
cd ~/Downloads
unzip -o fiwix-covox-c7i.zip
sudo bash fiwix-covox-c7i/install.sh FiwixOS-COVOX-C7H.img FiwixOS-COVOX-C7I.img
```

The installer verifies the exact parent kernel and label, clones the image, installs kernel/map/tools, generates matched synthetic audio fixtures and verifies that every installed utility matches its packaged bytes and is executable. It prints both new guest utilities before final publication. It does not alter the input or the swap disk. Boot the C7I image with the same emulator configuration. Keep C7H for rollback. No private media is included; the existing locally imported media is preserved.

## Timing

On Pop!_OS, start the following capture and immediately switch to Fiwix. Mute other host audio. Install `python3-numpy python3-scipy ffmpeg pulseaudio-utils` on the host if not already present.

```sh
cd ~/Downloads
bash fiwix-covox-c7i/capture-host.sh covox-c7i-capture.wav
```

Inside Fiwix as root:

```sh
covoxitest
```

The host records 420 seconds. The nine trials use identical synthetic 16-second signals: RTC window/expanded, PIT 8192 window/expanded, PIT 22050 window/expanded, PIT 8192 cached live, PIT 22050 cached live, PIT 22050 cached raw. The cached trials pre-read the same file before playback, log IDE IRQ delta and use ordinary PIT playback without window options. This is a warm-cache attempt, not a guarantee of cache residency. Independent host envelope measurement uses 10 ms resolution. Missing/ambiguous marker trains are rejected; rerun an individual mode with `capture-host.sh NAME.wav MODE` then `covoxitest MODE` inside Fiwix. The individual mode capture defaults to 75 seconds. Do not pause the VM during capture. Preserve the original WAV locally.

## Validation

Once capture completes, inside Fiwix:

```sh
covoxivalidate
```

Runs full private WAV at 22050 Hz with expanded windows (requires the existing `goa44k.wav` and `c7d-manifest`), concurrent synthetic disk-read CRC, 90 seconds PCM under genuine 16 MiB paging pressure, kernel regressions, watchdog recovery and lifecycle.  If the guest becomes unresponsive, use `sysdiag --flush` from another terminal and collect a paused snapshot rather than deleting the image.

## Collect

Pause 86Box after validation, and on Pop!_OS:

```sh
cd ~/Downloads
sudo bash fiwix-covox-c7i/collect-live.sh FiwixOS-COVOX-C7I.img > covox-c7i-results.txt
```

Upload `covox-c7i-results.txt` and `covox-c7i-capture.wav.analysis.txt`. Use `collect.sh` for a powered-off image. No need to upload the audio recording.
