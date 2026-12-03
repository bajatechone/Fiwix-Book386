#!/usr/bin/env python3
import os, subprocess, tempfile
from pathlib import Path
root=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as tmp:
    p=Path(tmp)
    for d in ['var/tmp','usr/share/audio','proc','bin']: (p/d).mkdir(parents=True)
    (p/'var/tmp/perf-build-label').write_text('v047-covox-c7e\n')
    (p/'usr/share/audio/c7d-manifest').write_text('1058444 123456 264600 49152 234567\n')
    for name in ('c7diag','interrupts'): (p/'proc'/name).write_text('dummy\n')
    keys='SwapPagesOut SwapPagesIn SwapIOErrors SwapReclaimCalls CleanReclaimPasses CleanReclaimFrames CleanReclaimAvoidedSwap BufferReusePreferred'.split()
    (p/'proc/meminfo').write_text(''.join(f'{k}: 0\n' for k in keys))
    (p/'proc/swapcheck').write_text('SwapAudit: PASS\n')
    run=p/'run';run.write_text((root/'guest/bin/covoxautotest').read_text().replace('/var/tmp',str(p/'var/tmp')).replace('/usr/share/audio',str(p/'usr/share/audio')).replace('/proc/',str(p/'proc')+'/'))
    mock=p/'bin/mock';mock.write_text('''#!/bin/bash
case "${0##*/}" in
 id) echo 0;; sync) echo sync-called >> "$TRACE";;
 c7read) echo read-called >> "$TRACE"; echo 'READ total=1058444'; echo "CRC32 decimal=${BADCRC:-123456}";;
 covoxplay) echo decode-called >> "$TRACE"; [[ " $* " == *' -b '* ]] || exit 9; echo 'WAV frames read: 264600; output frames: 49152';;
 *) exit 2;;
esac
''');mock.chmod(0o755)
    for name in ['id','sync','c7read','covoxplay']: (p/'bin'/name).symlink_to(mock)
    trace=p/'trace';env={**os.environ,'PATH':str(p/'bin')+':'+os.environ['PATH'],'TRACE':str(trace)}
    def test(mode,extra={},err=None):
        trace.write_text('');r=subprocess.run(['bash',str(run),mode],env={**env,**extra},stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=10)
        if err: assert r.returncode==1 and err in r.stdout,r.stdout
        else: assert r.returncode==0 and 'C7E PHASE FINISHED: 0 integrity failures' in r.stdout,r.stdout
        t=trace.read_text().splitlines();assert t[0]==('read-called' if mode=='--storage' else 'decode-called'),t
        if err: assert 'sync-called' not in t,t
        else: assert t[1:]==['sync-called','sync-called'],t
    test('--storage');test('--decode');test('--storage',{'BADCRC':'9'},'CRC32 mismatch')
    print('PASS: foreground read/decode paths, no pre-test sync, bad CRC rejected, counter deltas')
