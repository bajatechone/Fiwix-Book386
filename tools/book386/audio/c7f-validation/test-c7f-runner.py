#!/usr/bin/env python3
import os,subprocess,tempfile
from pathlib import Path
root=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp)
 for d in ('var/tmp','usr/share/audio','proc','bin'): (p/d).mkdir(parents=True)
 (p/'var/tmp/perf-build-label').write_text('v047-covox-c7f\n')
 (p/'usr/share/audio/c7d-manifest').write_text('52299116 566007834 13074768 2428764 2796034189\n')
 for f in ('c7diag','meminfo','interrupts'): (p/'proc'/f).write_text('test fixture\n')
 (p/'proc/swapcheck').write_text('SwapAudit: PASS\n')
 runner=p/'run';runner.write_text((root/'guest/bin/covoxautotest').read_text().replace('/var/tmp',str(p/'var/tmp')).replace('/usr/share/audio',str(p/'usr/share/audio')).replace('/proc/',str(p/'proc')+'/'))
 mock=p/'bin/mock';mock.write_text('''#!/bin/bash
case "${0##*/}" in
 id) echo 0;; sync) :;;
 covoxplay)
  echo "$*" >> "$TRACE"
  case "${*: -1}" in
   c7f-pit22-live.wav) n=529200;; goa44k.wav) n=6537384;; c7c-long-8192.raw) n=737280;; *) n=196608;;
  esac
  [[ ${BAD_SAMPLE:-} != "${*: -1}" ]] || n=$((n-1))
  echo "Bytes submitted: $n"; echo "Samples played: $n; underrun samples: ${UNDER:-0}"
  if [[ " $* " == *' -i '* ]]; then echo "ATA read windows: ${WINDOWS:-25}; RTC IRQs serviced inside windows: 12"; fi;;
 swappressure) echo 'PASS: basic paging, every byte verified.';;
 kerneltest) echo '=== Finished: 0 failures ===';;
 covoxrecover|covoxtest) echo PASS;;
 *) exit 2;;
esac
''');mock.chmod(0o755)
 for n in ('id','sync','covoxplay','swappressure','kerneltest','covoxrecover','covoxtest'): (p/'bin'/n).symlink_to(mock)
 env={**os.environ,'PATH':str(p/'bin')+':'+os.environ['PATH'],'TRACE':str(p/'trace')}
 def check(mode,extra={},expect=None):
  (p/'trace').write_text('');r=subprocess.run(['bash',str(runner),mode],env={**env,**extra},capture_output=True,text=True,timeout=10)
  if expect: assert r.returncode==1 and expect in r.stdout,(r.returncode,r.stdout,r.stderr)
  else: assert r.returncode==0 and 'C7F PHASE FINISHED: 0 failures' in r.stdout,(r.returncode,r.stdout,r.stderr)
  return (p/'trace').read_text().splitlines()
 commands=check('--capture');assert len(commands)==5 and commands[2].startswith('-i -w') and commands[-1].startswith('-p -r 22050')
 check('--capture',{'BAD_SAMPLE':'c7f-rtc-live.wav'},'sample accounting')
 check('--capture',{'WINDOWS':'0'},'window never exercised')
 check('--capture',{'UNDER':'1'},'sample accounting')
 check('--endurance');check('--pressure');check('--regression')
 (p/'proc/swapcheck').write_text('SwapAudit: FAIL\n');check('--capture',{},'swap audit')
 print('PASS: timing matrix, sample/underrun/window/audit failure detection, endurance, pressure, regression runner mocks')
