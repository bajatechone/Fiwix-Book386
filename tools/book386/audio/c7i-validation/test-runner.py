#!/usr/bin/env python3
import os,subprocess,tempfile
from pathlib import Path
root=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as d:
 p=Path(d)
 for name in ['var/tmp','usr/share/audio','proc','bin']:(p/name).mkdir(parents=True)
 (p/'var/tmp/perf-build-label').write_text('v047-covox-c7i\n')
 for name in ['meminfo','interrupts']:(p/'proc'/name).write_text('fixture\n')
 (p/'proc/swapcheck').write_text('SwapAudit: PASS\n')
 for n in ['c7g-pit-cached.wav','c7g-pit22-cached.wav','c7g-22050.raw']:(p/'usr/share/audio'/n).touch()
 runner=p/'runner';runner.write_text((root/'guest/bin/covoxitest').read_text().replace('/var/tmp',str(p/'var/tmp')).replace('/usr/share/audio',str(p/'usr/share/audio')).replace('/proc/',str(p/'proc')+'/'))
 mock=p/'bin/mock';mock.write_text('''#!/bin/bash
case "${0##*/}" in
id) echo 0;; sync|sleep) :;;
covoxplay)
 echo "$*" >> "$TRACE"
 n=131072; [[ " $* " != *' 22050 '* ]] || n=352800
 echo "Bytes submitted: $n"; echo "Samples played: $n; underrun samples: ${UNDER:-0}"
 if [[ " $* " == *' -i '* || " $* " == *' -a '* ]]; then clock=RTC; [[ " $* " != *' -p '* ]] || clock=PIT; echo "ATA read windows: ${WINDOWS:-25}; $clock IRQs serviced inside windows: ${WINDOWS:-25}"; [[ $clock != PIT ]] || echo 'PIT deferred tick-due IRQ entries: 4' ; fi; if [[ " $* " == *' -a '* ]]; then echo "Expanded ATA windows: ${EXT:-25}; IRQs serviced: ${EXT:-25}"; fi;;
*) exit 2;; esac
''');mock.chmod(0o755)
 for n in ['id','sync','sleep','covoxplay']:(p/'bin'/n).symlink_to(mock)
 env={**os.environ,'PATH':str(p/'bin')+':'+os.environ['PATH'],'TRACE':str(p/'trace')}
 def check(mode,extra={},rc=0):
  (p/'trace').write_text('');r=subprocess.run(['bash',str(runner),mode],env={**env,**extra},capture_output=True,text=True,timeout=10);assert r.returncode==rc,(r.stdout,r.stderr,r.returncode);return r.stdout,(p/'trace').read_text().splitlines()
 s,c=check('all');assert len(c)==9 and 'C7I COMPLETE' in s and c[0].startswith('-i -w')
 s,c=check('pit22-cached');assert len(c)==1 and '22050' in c[0]
 s,c=check('rtc-window',{'WINDOWS':'0'},1);assert 'inconclusive' in s
 s,c=check('pit-window');assert len(c)==1 and '-p -i' in c[0]
 check('pit22-window',{'WINDOWS':'0'},1)
 check('pit-expanded',{'EXT':'0'},1)
 check('pit22-raw-cached',{'UNDER':'1'},1)
 (p/'proc/swapcheck').write_text('SwapAudit: FAIL\n');check('rtc-window',{},1)
 print('PASS all nine modes, individual selection, accounting, window evidence and swap audit guards')
