#!/usr/bin/env bash
# Build installable FiwixOS packages on the Linux host.
set -euo pipefail
umask 022

book386=$(cd -- "$(dirname -- "$0")" && pwd)
root=$(cd -- "$book386/../.." && pwd)
if [[ $# -lt 1 || $# -gt 2 ]]; then
    printf 'Usage: %s OUTPUT_DIR [audio|mpg123|dos]\n' "$0" >&2
    exit 1
fi
output=$1
mkdir -p -- "$output"
scratch=$(mktemp -d "$output/.build.XXXXXX")
trap 'rm -rf -- "$scratch"' EXIT

version=0
tag=$(git -C "$root" describe --tags --exact-match --match 'r[0-9]*' --dirty 2>/dev/null || true)
if [[ $tag =~ ^r([0-9]+)$ ]]; then
    version=${BASH_REMATCH[1]}
elif commit=$(git -C "$root" rev-parse --short HEAD 2>/dev/null); then
    version="0+git.$commit"
fi

payload="$scratch/payload"
envelope="$scratch/envelope"
mkdir -p "$envelope"

case ${2:-audio} in
    audio)
        package=fiwix-book386-audio
        description='OSS, Covox and OPL3 MIDI playback tools for Fiwix-Book386'
        url=https://github.com/bajatechone/Fiwix-Book386
        bash "$book386/build-audio-tools.sh" "$payload/usr/bin"
        install -Dm644 "$root/LICENSE" "$payload/usr/share/licenses/$package/LICENSE"
        ;;
    mpg123)
        package=mpg123
        description='Fixed-point MP3 player with OSS output for Fiwix-Book386'
        url=https://www.mpg123.de/
        python3 -B "$book386/build-mpg123.py" "$root/build/mpg123/downloads" "$payload" "$scratch"
        ;;
    dos)
        package=fiwix-book386-dos
        description='Experimental DOS runtime for the Book386 desktop'
        url=https://github.com/bajatechone/Fiwix-Book386
        mkdir -p "$payload/usr/bin"
        gcc -m32 -march=i386 -O2 -ffreestanding -fno-pie -fno-stack-protector \
            -fcf-protection=none -nostdlib -no-pie -static -Wl,--build-id=none \
            -DBOOK386_LIVE_MIDI \
            -I "$root/include" "$book386/guest/start.S" "$book386/guest/dos-monitor.c" \
            "$book386/guest/dos-audio.c" "$book386/guest/dos-ems.c" "$book386/guest/dos-vga.c" \
            "$book386/guest/dos-dpmi.c" \
            "$book386/audio/src/midiplay.c" \
            -o "$payload/usr/bin/book386-dos"
        mkdir -p "$payload/usr/share/book386/dos"
        for driver in ems xms; do
            as --32 -o "$scratch/dos-$driver-device.o" "$book386/guest/dos-$driver-device.S"
            ld -m elf_i386 -Ttext 0 -e 0 --oformat binary \
                -o "$payload/usr/share/book386/dos/BOOK${driver^^}.SYS" "$scratch/dos-$driver-device.o"
        done
        as --32 -o "$scratch/dos-realdoom.o" "$book386/guest/dos-realdoom.S"
        ld -m elf_i386 -Ttext 0 -e 0 --oformat binary \
            -o "$payload/usr/share/book386/dos/BOOKDOOM.COM" "$scratch/dos-realdoom.o"
        install -Dm644 "$root/LICENSE" "$payload/usr/share/licenses/$package/LICENSE"
        ;;
    *) printf 'Unknown package: %s\n' "$2" >&2; exit 1 ;;
esac

cat > "$scratch/control" <<EOF
Package: $package
Version: $version
Architecture: i386
Maintainer: Fiwix-Book386 contributors
Description: $description
URL: $url

EOF

# FiwixOS uses the tar-based opkg format.
tar --owner=0 --group=0 --numeric-owner -czf "$envelope/data.tar.gz" -C "$payload" .
tar --owner=0 --group=0 --numeric-owner -czf "$envelope/control.tar.gz" -C "$scratch" control
printf '2.0\n' > "$envelope/debian-binary"
archive="${package}_${version}_i386.ipk"
tar --owner=0 --group=0 --numeric-owner -czf "$scratch/$archive" -C "$envelope" .
mv -f -- "$scratch/$archive" "$output/$archive"
printf '%s\n' "$output/$archive"
