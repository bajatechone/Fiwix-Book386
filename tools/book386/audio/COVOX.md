# Covox PCM audio (C1–C6)

**Current development status:** see [AUDIO-STATUS.md](AUDIO-STATUS.md).
The sections below are historical milestone notes; older limits and pending
items describe those builds, not the current C6 driver.

## C1 / A6 experimental PCM driver

Target: Book386's write-only 8-bit mono DAC at I/O 0x278. The vendor describes the board at https://www.8086cpu.com/lm6/112.html. In 86Box, enable a parallel port at 0x278 and attach **LPT DAC / Covox Speech Thing**. Leave the previously working OPL3 sound card configured. On real hardware enable Covox (Fn+6); consult the hardware manual. The device cannot be reliably autodetected. The kernel does not write to the DAC or modify the RTC until a privileged client starts playback.

The driver uses RTC periodic IRQ8 at 2048, 4096 or 8192 samples/s, independently of PIT IRQ0 (100 Hz). It refuses to start if another RTC interrupt source is enabled, the RTC divider is nonstandard or IRQ8 is shared. It saves and restores RTC registers A/B on stop or last close. CMOS index/data reads are now atomic with respect to IRQs. Playback is unsigned 8-bit mono PCM; a 4096-byte kernel FIFO and bounded 256-byte copies avoid user memory accesses from IRQ context. There is no DMA. Interrupt latency can cause dropped sample periods or distortions; the underrun counter measures empty FIFO requests, not lost RTC interrupts. High interrupt rates may impose significant CPU cost on a 386SX.

Create `/dev/covox` as root if the installer did not create it: `mknod -m 600 /dev/covox c 241 0`. Exclusive write access; root only. This is a custom API, not OSS or Sound Blaster-compatible. Scalar ioctls in `include/fiwix/covox.h` configure rate, start, stop, mark end of input, and return FIFO occupancy, played samples, underrun samples and active state. Write calls accept up to 256 bytes (partial writes possible); full FIFO returns EAGAIN. Preload, START, continue feeding, END, poll until empty, STOP and close. STOP discards remaining samples; close stops immediately. An empty active FIFO emits midpoint silence; after END, silence is not counted as underrun. The client must stop or close promptly after drain. No device writes at boot, but root must ensure the target I/O port is the DAC, not a printer.

`make -j4 && make check && make book386-tests` builds kernel, System.map.gz, covoxtest and covoxplay. In Fiwix run `covoxtest 2048`, `covoxtest 4096`, then `covoxtest 8192`; each produces two one-second triangle tones (440 and 660 Hz) and prints played/underrun samples. Expected played counts 4096, 8192, 16384. The test checks exclusive access, rate validation, stop and active close/reopen. Test wall-clock duration; missed IRQs are not detectable from FIFO counters alone. The player accepts raw unsigned 8-bit mono at those exact rates. Convert any recording on host with `ffmpeg -i song.mp3 -ac 1 -ar 8192 -f u8 song.raw` and copy to guest; play with `covoxplay 8192 song.raw`. This is not native MP3 decoding or WAV parsing. Stop with Ctrl+C (last close mutes output).

Run `opltest`, `midiplay /usr/share/midi/gm-audition.mid` and `kerneltest` again. Use `time covoxtest 8192`, compare against two seconds, and test concurrent MIDI and swap separately before increasing sample rates. Host fixtures cover queue wrap, ordered sample output, register restoration, conflict detection, and EOF/underrun behavior. Actual IRQ timing, audible output, multitasking and physical hardware must still be validated. Do not call it hardware-tested yet.

## C2 optimized playback

C2 retains the C1 device ABI and rates. The default IRQ8 entry is a dedicated
386 assembly handler: it saves EAX/EDX, addresses kernel state via SS, reads
RTC status C, outputs one sample, acknowledges slave then master PIC and
returns with IRET. No generic interrupt mask/unmask, C handler call, bottom
halves or scheduling per sample; normal IRQ0 still runs those services.
The generic C path remains selectable via `covoxplay -g RATE file.raw` or
`covoxtest -g RATE` for comparison. The driver checks RTC exclusivity at start.

A 16 KiB FIFO (2 seconds at 8192 Hz) and up-to-4096-byte writes replace the
4 KiB/256-byte C1 setup. A single producer reserves free FIFO space, copies
using REP MOVS while interrupts are enabled, then commits with interrupts
briefly disabled; IRQ8 cannot consume uncommitted bytes. START/STOP/END/rate
changes are rejected during a writer reservation. WAIT/DRAIN ioctls sleep
interruptibly until FIFO half-empty/empty, woken from ordinary PIT timer
bottom halves with a bounded no-progress watchdog. No high-rate polling.
The kernel's 100 Hz PIT rate is unchanged. New diagnostic ioctls report
IRQ8 deliveries and elapsed PIT ticks. C2 programs report submitted bytes,
played samples, underruns, IRQ count, elapsed ticks, expected duration.

Run `time covoxtest 8192` (16384 samples, nominal 2 s), then
`time covoxtest -s 8192` (65536 samples, nominal 8 s, exercises refill waits).
Compare `time covoxtest -g -s 8192` if fast mode is problematic. The private
GOA raw fixture has 2428764 bytes, nominal 296.48 seconds at 8192 Hz; run
`time covoxplay 8192 /usr/share/audio/goa.raw; echo $?` and measure wall time
outside the guest as well. An empty FIFO counter cannot detect lost RTC
interrupts and guest timekeeping may be inaccurate under load. Compare
PIT ticks against outside elapsed time; do not treat guest time as a CPU
benchmark without that check. Run `kerneltest` and `opltest` afterward.
Actual 86Box IRQ delivery, CPU time, pitch and physical hardware remain to
be verified. Host checks exercise C queue/driver and extracted ISR sample
instructions with mocked ports, not actual interrupt entry or I/O.

## C3 refill backpressure

C2 guest results showed zero underruns and correct sample counts, but roughly
84% reported process CPU during a 19-second 8192 Hz recording, with both
IRQ paths. A plausible source is the partial-write retry loop: at high
IRQ rates, a few bytes may become free between successive writes so EAGAIN
never occurs and the player never sleeps. C3 requires a full bounded write
(up to 4096 bytes) while active or returns EAGAIN without consuming input.
The player also waits after partial success (compatible with C2) and reports
write, wait, partial-write and EAGAIN counts. The 8192-byte low watermark,
16 KiB FIFO and fast IRQ8 timing are unchanged. The fix is verified by a
mocked one-byte-per-attempt refill test; actual CPU improvement is pending
86Box measurement. No claim is made that this resolves all audible jitter.

## C4 — sample interval diagnostics
C3 guest playback of the 19-second GOA excerpt: 155648/155648 samples,
zero underruns, 55 writes (38 successful), 17 waits, no short writes;
fast path process CPU 0.16 s vs 16.18 s for C2. Guest reports audible
quality still slightly off. Kerneltest was run; log not yet supplied.
C4 retains the RTC sample clock and the C3 queue. `-j` enables a PIT
channel-0 latch immediately after each DAC output, records min/max phase
gap and gaps above 150% or below 50% of nominal. Both handlers implement
the probe, off by default. Reading PIT channel 0 is atomic to avoid
interleaving with gettimeofday. The probe measures modulo 11931 PIT clocks
(~10 ms), so long stalls can alias, and tracing itself costs port I/O.
It is not a hardware timestamp or a test of host audio buffering.
The scheduler PIT remains at 100 Hz. Higher sample rates, a replacement
clock and native WAV parsing remain separate development milestones.

## C4.1 — containment of generic trace reboot
C4 guest reports a reboot with `-g -j`. The fast traced reference played
49152/49152 bytes, no underruns, 615 PIT ticks, 49225 gaps with min/max
41/900 clocks (nominal 145), 125 late and 22 short. Trace adds I/O and
these numbers are not proof of uninstrumented jitter. C4.1 rejects generic
plus trace in either ioctl order and at start, and removes generic probe
code. The player rejects the flag combination before opening the device.
Generic untraced and fast traced/untraced remain available. Root cause
of the reboot is not established; possible nesting/stack pressure in the
generic ISR. Higher rates and a new clock remain future work.

## C5 — optional experimental PIT/IRQ0 sample clock
C4.1 guest screenshots show the unsafe generic trace flags correctly rejected;
49152/49152 reference samples at 8192 Hz (608 ticks untraced, 615 traced),
32768/32768 samples at 4096 Hz (806 ticks), zero underruns and no short
writes. Fast trace: 49216 intervals, min/max 41/773 PIT clocks, nominal
145, 137 late and 20 early. Audible quality was previously reported off.
C3 guest kerneltest completed with zero failures (not swap stress under audio).

C5 adds opt-in `-p` IRQ0 playback, retaining RTC defaults and restrictions.
PIT channel 0 is programmed at the next ordinary IRQ0 edge, and the
sample handler outputs one byte and acknowledges only the master PIC.
An oscillator-clock accumulator invokes the existing generic timer
path once per 11931 source clocks, on average, not per PCM IRQ.
On stop DAC output ceases immediately; the timer restores its normal
frequency at the next logical tick. Restoration discards less than one
sample interval of phase; this is not a bit-exact clock transition.
gettimeofday snapshots coarse time and phase with interrupts disabled;
user memory is written after restoring flags. In PIT mode the sub-tick
calculation uses the current audio divisor and accumulated phase.
PIT mode excludes both generic IRQ8 and the RTC phase-tracing option.

The PIT divisor is rounded to the nearest integer; requested rates and
actual frequencies differ slightly. Hardware timer interrupts can be
coalesced when masked or delayed; software division cannot reconstruct
lost edges. Guest time can therefore run slow, particularly at high rates.
High-frequency IRQ0 can also delay other interrupts. Treat this as an
experiment, not a production timekeeping fix. Test 8192 first, compare
against RTC on the same bytes, check external wall time and kerneltest,
then try 11025, 16000, 22050. The limit is intentionally 22050 for now.
If a test stalls or resets, revert to the known C4.1 image and report rate
and mode. Host fixtures do not prove interrupt priority, clock accuracy,
latency or audible quality on 86Box or Book386 hardware.

## C6 — lower-cost sample queue and experimental higher rates

C5 guest validation played 1,718,010 samples in four 30-second streams
at 8192, 11025, 16000 and 22050 Hz under concurrent computational workloads,
with zero reported underruns/short writes; kerneltest and swap audit passed.
There was no actual swap pressure. User reported good sound during a
manually interrupted 22 kHz GOA song test; no full-song endurance result.
The 4M integer benchmark took 12.912 s idle and 16.260, 17.904, 21.652,
29.108 s during playback, respectively. The last timing is provisional
because the combined workload may have outlasted the 30-second stream.

C6 uses monotonic published/consumed positions instead of separate used,
played and wrapped tail counters. The producer copies before publishing;
only the IRQ consumer increments the tail. Queue occupancy is head-tail;
indices are masked on buffer access. Stop discards queued bytes by setting
head=tail, preserving the played count. A single open is limited to
INT_MAX published bytes (reopen for larger streams). The RTC and PIT
handlers use the same queue. The ordinary PIT sample path now checks PLAY
first, updates just the tail, and computes the logical clock phase in EDX.
This removes nine executed instructions from the ordinary nonempty,
non-tick fast path (33 to 24, counting IRET and taken/not-taken branches).
It does not eliminate the hardware IRQ/IRET, DAC write or explicit PIC EOI.
No global PIC mode, priority or kernel interrupt-enable policy changes.
Performance improvement on 386SX must be measured, not inferred from
instruction count. RTC is still the default and -g -j remains prohibited.

PIT mode additionally accepts 32000 and 44100 Hz, experimental only.
Actual integer-divisor frequencies are approximately 32248 and 44191 Hz.
Use a separate image; start with the validated 22050 rate, then run short
32000 and 44100 Hz tests separately. Stop escalation if the guest stalls,
resets, drifts or sounds worse. In particular, missed IRQ0 edges can slow
guest time without increasing the underrun counter. An external stopwatch
is needed. The hardware cannot reproduce more than unsigned 8-bit mono PCM.

Native WAV input: `covoxplay -p -w file.wav`. Streaming RIFF integer PCM
8/16-bit mono/stereo accepted at supported rates; stereo downmixed and
16-bit converted to unsigned 8-bit in place, no resampling, compression,
24-bit, IEEE float or WAVE_FORMAT_EXTENSIBLE. Raw mode is unchanged.
Host fixtures cover chunk bounds, padding, short reads, conversion and
all eight PIT divisors. A 60-second workload fixture permits separate
integer and syscall overlap checks; compare against C5 using the same
4,000,000-iteration integer program and independently measured wall time.
