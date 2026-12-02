# C6 validation utilities

These are the scripts used in the C6 image tests, retained for reproducibility.
`make book386-tests` builds `covoxbench`, `covoxplay`, `covoxtest` and the
regular guest suite. Install those binaries and the scripts `covoxvalidate`,
`covoxautotest` and optionally `covoxfulltest` into `/bin` on a **copy** of a
working FiwixOS image. The scripts require the build label
`v047-covox-c6` in `/var/tmp/perf-build-label`; only set it for that build.
Create the Covox node as described in the root README. Generate replacement
synthetic fixtures on the host using `make-fixtures.py OUTPUT_DIRECTORY`
and copy them into `/usr/share/audio`. These replacement fixtures have the
same rates, formats and durations as the test set, but are not asserted to
be byte-identical to the original fixtures. No private music is included.

Start with `covoxvalidate 22050` and `kerneltest` separately. The original
`covoxautotest` automatically escalates to 32/44.1 kHz and is **experimental**;
32 kHz appeared to hang in testing. Do not run it unattended. Ctrl+C stopped
the observed stall but the final kerneltest was skipped. The safer shorter
runner is planned for C7. `collect.sh IMAGE.img` on the Linux host as root
reads logs from the powered-off, unmounted two-partition MBR image; it does
not modify the image. `prepare-wav.py INPUT.wav OUTPUT_DIRECTORY` prepares
an optional local 44.1 kHz stereo 16-bit PCM WAV and 30-second excerpt; the
output names are those expected by the historical scripts. Copy the resulting
files into the guest locally. `covoxfulltest` expects a private 22 kHz raw
file with the original test name and length and is not a general-purpose
player; use `covoxplay -p RATE file.raw` instead for other recordings.
