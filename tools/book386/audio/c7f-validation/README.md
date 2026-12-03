# C7F audio validation

C7F is guest-functionally validated on an emulated 40 MHz 386SX with 16 MiB RAM. Independent audio timing remains incomplete. See [results](../C7F-RESULTS.md).

Build using the root README. Install the kernel and guest commands, create `/dev/covox` (character major 241 minor 0, root-only), copy generated audio fixtures to `/usr/share/audio`, and set `/var/tmp/perf-build-label` to `v047-covox-c7f` in a disposable guest. Configure an LPT DAC at 0x278 and the marked IDE swap disk. To generate fixtures manually: `python3 make-c7f-fixtures.py OUTPUT_DIR`.

On the Linux host, install Python NumPy/SciPy, ffmpeg and pulseaudio-utils. Run `bash capture-host.sh capture.wav`, then immediately run `covoxautotest` in the guest. Other guest phases: `covoxautotest --endurance` (requires locally imported full-length test WAV and manifest), `--pressure` (requires C7C long PCM fixture), and `--regression`. The collector operates on a powered-off image, or use `collect-live.sh` with 86Box paused. `sysdiag --flush` collects live diagnostics. No private audio is distributed.

`-i` selects the optional RTC-only PIO read interrupt windows; not compatible with PIT, generic IRQ8 or offline decode. The default remains unchanged. This mode is not hardware-validated. Host marker correlation is not an audio quality certification.
