#!/usr/bin/env bash
# Native x87 reference for no-libc tests, x86-64 wrapper ONLY for host validation.
set -euo pipefail
base=$(cd -- "$(dirname -- "$0")" && pwd); T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
ulimit -c 0
for name in x87-matrix x87-trans x87-deferred-clear x87-result-semantics x87-special x87-trans-special; do
  sed 's/movl \$1,%eax$/movl $60,%eax/;s/int \$0x80/movl %ebx,%edi; syscall/' "$base/$name.S" > "$T/$name.S"
  as --64 "$T/$name.S" -o "$T/$name.o"; ld -m elf_x86_64 -o "$T/$name" "$T/$name.o"
  "$T/$name"; echo "PASS native reference: $name"
done
# The oracle has both write and exit syscalls; adapt only the reference wrapper.
python3 - "$base" "$T" <<'ORACLE'
from pathlib import Path
import sys, subprocess
b,t=map(Path,sys.argv[1:]);s=(b/'x87-oracle.S').read_text()
s=s.replace('movl $4,%eax\n movl $1,%ebx\n movl $message,%ecx\n movl $15,%edx\n int $0x80','movl $1,%eax\n movl $1,%edi\n movl $message,%esi\n movl $15,%edx\n syscall').replace('movl $1,%eax\n int $0x80','movl $60,%eax\n movl %ebx,%edi\n syscall')
(t/'oracle.S').write_text(s)
subprocess.run(['as','--64','-I',str(b),str(t/'oracle.S'),'-o',str(t/'oracle.o')],check=True)
subprocess.run(['ld','-m','elf_x86_64','-o',str(t/'oracle'),str(t/'oracle.o')],check=True)
subprocess.run([str(t/'oracle')],check=True)
print('PASS native reference: 768-case binary80 oracle')
ORACLE
python3 - "$base" "$T" <<'PY'
from pathlib import Path
import sys,subprocess,signal
b,t=map(Path,sys.argv[1:]); s=(b/'x87-pending-probe.S').read_text()
s=s.replace(' movl $4,%eax\n movl $1,%ebx\n movl $msg,%ecx\n movl $len,%edx\n int $0x80',' movl $1,%eax\n movl $1,%edi\n movl $msg,%esi\n movl $len,%edx\n syscall').replace('exit: movl $1,%eax\n int $0x80','exit: movl $60,%eax\n movl %ebx,%edi\n syscall')
(t/'probe.S').write_text(s)
for i,name in enumerate(('invalid','denormal','precision','overflow','underflow')):
    subprocess.run(['as','--64','--defsym',f'CASE={i}',str(t/'probe.S'),'-o',str(t/'probe.o')],check=True)
    subprocess.run(['ld','-m','elf_x86_64','-o',str(t/'probe'),str(t/'probe.o')],check=True)
    p=subprocess.run([str(t/'probe')],capture_output=True)
    assert p.returncode==-signal.SIGFPE and b'Pending exception status observed' in p.stdout,(name,p.returncode,p.stdout)
    print('PASS native reference: pending',name)
PY

python3 - "$base" "$T" <<'PYREF'
from pathlib import Path
import sys,subprocess
b,t=map(Path,sys.argv[1:])
for name in ('x87-edge','x87-nan-matrix','x87-loop'):
    s=(b/(name+'.S')).read_text()
    if name=='x87-loop':s=s.replace('pushfl','pushfq').replace('popl %eax','popq %rax')
    s=s.replace('movl $4,%eax\n movl $1,%ebx\n movl $message,%ecx\n movl $15,%edx\n int $0x80','movl $1,%eax\n movl $1,%edi\n movl $message,%esi\n movl $15,%edx\n syscall').replace('movl $1,%eax\n int $0x80','movl $60,%eax\n movl %ebx,%edi\n syscall')
    (t/'extra.S').write_text(s)
    subprocess.run(['as','--64','-I',str(b),str(t/'extra.S'),'-o',str(t/'extra.o')],check=True)
    subprocess.run(['ld','-m','elf_x86_64','-o',str(t/'extra'),str(t/'extra.o')],check=True)
    subprocess.run([str(t/'extra')],check=True);print('PASS native reference:',name)
PYREF
