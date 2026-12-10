#!/usr/bin/env bash
# Boot a raw FiwixOS disk with standard VGA or the Book386 GD5428.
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
    rtl8019as)
        if [[ $qemu != "$local_qemu" ]] || ! "$qemu" -device rtl8019as,help >/dev/null 2>&1; then
            printf 'The RTL8019AS needs the local QEMU build. Run make build-qemu first.\n' >&2
            exit 1
        fi
        network=(-netdev user,id=book386net -device rtl8019as,netdev=book386net)
        ;;
    *) printf 'Set QEMU_NET to rtl8019as, 1 (ISA NE2000), or 0 (disabled).\n' >&2
       exit 1 ;;
esac

cpu=${BOOK386_QEMU_CPU:-486}
case $cpu in
    486) cpu=486,fpu=off,vme=off,pse=off ;;
    386sx) ;;
    *) printf 'Set QEMU_CPU to 486 or 386sx.\n' >&2
       exit 1 ;;
esac

case ${BOOK386_QEMU_VIDEO:-std} in
    std) video=(-vga std) ;;
    gd5428)
        video=(-vga none -device isa-cirrus-vga,book386-gd5428=on,vgamem_mb=2)
        # Use the compositor's keyboard focus directly when running under Wayland.
        if [[ -n ${WAYLAND_DISPLAY:-} && -z ${SDL_VIDEODRIVER:-} ]]; then
            export SDL_VIDEODRIVER=wayland,x11
        fi
        ;;
    *) printf 'Set QEMU_VIDEO to std or gd5428.\n' >&2
       exit 1 ;;
esac

audio=()
case ${BOOK386_QEMU_OPL3:-0} in
    0) ;;
    1) audio+=(-device book386-opl3,audiodev=book386audio) ;;
    *) printf 'Set QEMU_OPL3=1 to attach the OPL3 adapter, or omit it to disable audio.\n' >&2
       exit 1 ;;
esac

case ${BOOK386_QEMU_COVOX:-0} in
    0) ;;
    1) # Use an instruction clock so the guest PIT and DAC share paced virtual time.
       audio+=(-parallel none -device book386-covox,audiodev=book386audio
               -icount shift=7,align=on -rtc clock=vm) ;;
    *) printf 'Set QEMU_COVOX=1 to attach the Covox DAC, or omit it to disable Covox.\n' >&2
       exit 1 ;;
esac

if [[ ( $cpu == 386sx || ${#audio[@]} -gt 0 || ${BOOK386_QEMU_VIDEO:-std} == gd5428 ) && $qemu != "$local_qemu" ]]; then
    printf 'The 386SX, OPL3, Covox and GD5428 options need the local QEMU build. Run make build-qemu first.\n' >&2
    exit 1
fi
if ((${#audio[@]})); then
    audio=(-audiodev sdl,id=book386audio "${audio[@]}")
fi

bios=()
if [[ $cpu == 386sx ]]; then
    if [[ ! -r ${BOOK386_QEMU_386_BIOS:-} ]]; then
        printf 'The 386SX BIOS is missing. Run make build-qemu first.\n' >&2
        exit 1
    fi
    bios=(-bios "$BOOK386_QEMU_386_BIOS")
fi

case ${BOOK386_QEMU_SNAPSHOT:-1} in
    0) snapshot=() ;;
    1) snapshot=(-snapshot) ;;
    *) printf 'Set QEMU_SNAPSHOT to 0 or 1.\n' >&2
       exit 1 ;;
esac

# Hold the same flock as the 86Box launcher while QEMU uses the raw image.
exec 9< "$1"
if ! flock -n 9; then
    printf 'Disk image is in use: %s\n' "$1" >&2
    exit 1
fi

# QEMU escapes a literal comma in option values by doubling it.
image=${1//,/,,}
"$qemu" -machine isapc -accel tcg -cpu "$cpu" "${bios[@]}" \
    -m 16 "${video[@]}" "${network[@]}" "${audio[@]}" \
    "${snapshot[@]}" -drive "file=$image,format=raw,if=ide,index=0" -boot c
