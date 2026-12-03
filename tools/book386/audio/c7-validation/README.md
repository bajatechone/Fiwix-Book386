# C7E validation tools

C7E is the current 86Box-tested kernel baseline. Run `make`, `make check` and `make book386-tests` in the repository root. Copy the rebuilt kernel and guest binaries to a **copy** of a working FiwixOS disk (see root README). Copy the scripts from `guest/bin/` into `/bin` with executable permissions, and write `v047-covox-c7e` to `/var/tmp/perf-build-label` only when actually running C7E. Create the Covox device as described in the root README. These scripts require the existing swap test tools and marked swap disk.

Generate synthetic fixtures on the Linux host (Python 3):

```sh
python3 generate-reference.py /tmp/c7-audio
python3 make-fixtures.py /tmp/c7-audio
python3 make-endurance.py /tmp/c7-audio /tmp/c7-midi
```

Copy audio fixtures into the guest `/usr/share/audio/` and MIDI fixtures into `/usr/share/midi/`. The generator uses new synthetic tones, not the original private media or original C7 reference fixture. For full-song tests, locally supply a WAV named `goa44k.wav` (44.1 kHz stereo PCM16, up to 840 s) in the audio directory and run `python3 prepare-c7d.py /tmp/c7-audio` on the host (requires ffmpeg). Copy that WAV, generated raw PCM and manifest into the guest audio directory. No private recording is included.

As root in the guest: `covoxautotest` (storage), then `covoxautotest --decode`, `--pressure`, `--regression`, `--raw`, `--rtc` and `--pit` (each as a separate invocation). `sysdiag --flush` collects live diagnostics. Ctrl+Alt+G snapshots; Ctrl+Alt+H snapshots and aborts Covox. `covoxc7ctest --capture` plays synthetic clock markers for the independent host capture script. `collect-live.sh` requires a paused 86Box raw disk, root, loop devices and e2fsprogs; it collects from a temporary snapshot, which cannot include unflushed guest buffers. `collect.sh` is for powered-off images. This source publication does not include the prior binary installer or disk image.

See [C7E results](../C7E-RESULTS.md) for measured results and remaining limitations.
