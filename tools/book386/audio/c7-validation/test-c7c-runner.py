#!/usr/bin/env python3
"""Exercise orchestration on a disposable host mock; no guest/kernel emulation."""
import os, subprocess, tempfile
from pathlib import Path
root=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as td:
 p=Path(td); (p/'var/tmp').mkdir(parents=True);(p/'usr/share/audio').mkdir(parents=True);(p/'usr/share/midi').mkdir();(p/'bin').mkdir();(p/'proc').mkdir()
 (p/'var/tmp/perf-build-label').write_text('v047-covox-c7e\n');(p/'proc/swapcheck').write_text('SwapAudit: PASS\n')
 (p/'proc/meminfo').write_text('');(p/'usr/share/audio/c7c-full-frames').write_text('264600\n');(p/'usr/share/audio/goa44k.wav').touch()
 runner=p/'runner'; runner.write_text((root/'guest/bin/covoxc7ctest').read_text().replace('/var/tmp',str(p/'var/tmp')).replace('/usr/share',str(p/'usr/share')).replace('/proc/',str(p/'proc')+'/'))
 mock=p/'bin/mock';mock.write_text('''#!/bin/bash
name=${0##*/}
case "$name" in
 id) echo 0;; sync) :;; sleep) /bin/sleep .025;;
 kerneltest) echo '=== Finished: 0 failures ===';;
 covoxrecover) echo 'PASS: watchdog';;
 covoxtest) echo 'Bytes submitted: 16384'; echo 'Samples played: 16384; underrun samples: 0';;
 covoxbench-short) /bin/sleep .22; echo 'Integer iterations: 2000000; checksum: 0x569f2e89';;
 midiplay) /bin/sleep .22; echo 'PASS: playback complete';;
 swappressure) /bin/sleep .46; echo 'PASS: basic paging, every byte verified.';;
 awk) case "$2" in k=SwapIOErrors:) echo 0;; *) f="$MOCK_COUNTER"; n=$(cat "$f"); echo $((n+1)) > "$f"; echo "$n";; esac;;
 covoxplay)
  rate=8192; for a in "$@"; do case "$a" in 8192|11025|16000|22050) rate=$a;; esac; done
  case "${@: -1}" in
   c7c-long-*) sec=90; /bin/sleep .72;; c7-bench-*) sec=24; /bin/sleep .40;; c7c-clock-*) sec=8;; c7c-endurance.wav|c7c-music.wav) sec=30;; goa44k.wav|c7-ref-*) sec=6;; *) exit 99;; esac
  count=$((sec*rate)); echo "Bytes submitted: $count"; echo "Samples played: $count; underrun samples: ${MOCK_UNDERRUN:-0}";;
 *) exit 99;;
esac
''');mock.chmod(0o755)
 for n in ['id','sync','sleep','kerneltest','covoxrecover','covoxtest','covoxbench-short','midiplay','swappressure','awk','covoxplay']:(p/'bin'/n).symlink_to(mock)
 (p/'counter').write_text('0\n');env={**os.environ,'PATH':str(p/'bin')+':'+os.environ['PATH'],'MOCK_COUNTER':str(p/'counter')}
 def run(*args,bad=False):
  r=subprocess.run(['bash',str(runner),*args],env={**env,**({'MOCK_UNDERRUN':'7'} if bad else {})},stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=30)
  if bad: assert r.returncode==1 and 'FAIL: PCM count/underrun mismatch' in r.stdout,r.stdout
  else: assert r.returncode==0 and 'C7E REGRESSION TEST FINISHED: 0 failures' in r.stdout,r.stdout
 run();run('--capture');run('--capture',bad=True)
 print('PASS: mocked default suite, concurrent child cleanup/accounting, capture and underrun rejection')
