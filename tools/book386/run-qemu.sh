#!/usr/bin/env bash
# Boot a raw FiwixOS disk for a quick VGA smoke test.
set -euo pipefail

if [[ $# != 1 || ! -f $1 || ! -r $1 ]]; then
    printf 'Run make prepare-image first, or use make run-qemu IMAGE=/path/to/bootable-fiwixos.raw\n' >&2
    exit 1
fi
local_qemu=${BOOK386_QEMU_LOCAL:-}
qemu=qemu-system-i386
if [[ -n $local_qemu && -x $local_qemu ]]; then
    qemu=$local_qemu
elif ! command -v "$qemu" >/dev/null; then
    printf 'qemu-system-i386 is missing. Run make build-qemu or make install-qemu first.\n' >&2
    exit 1
fi

case ${BOOK386_QEMU_NET:-0} in
    0) network=(-nic none) ;;
    1) network=(-netdev user,id=book386net
                -device ne2k_isa,netdev=book386net,iobase=0x300,irq=9) ;;
    *) printf 'Set QEMU_NET=1 to attach an ISA NE2000, or omit it to disable networking.\n' >&2
       exit 1 ;;
esac

audio=()
case ${BOOK386_QEMU_OPL3:-0} in
    0) ;;
    1) if [[ $qemu != "$local_qemu" ]]; then
           printf 'QEMU_OPL3=1 needs the local OPL3 build. Run make build-qemu first.\n' >&2
           exit 1
       fi
       audio=(-audiodev sdl,id=book386audio -device book386-opl3,audiodev=book386audio) ;;
    *) printf 'Set QEMU_OPL3=1 to attach the OPL3 adapter, or omit it to disable audio.\n' >&2
       exit 1 ;;
esac

# QEMU escapes a literal comma in option values by doubling it.
image=${1//,/,,}
exec "$qemu" -machine isapc -accel tcg -cpu 486,fpu=off,vme=off,pse=off \
    -m 16 -vga std "${network[@]}" "${audio[@]}" \
    -snapshot -drive "file=$image,format=raw,if=ide,index=0" -boot c
