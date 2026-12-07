#!/usr/bin/env bash
# Build installable FiwixOS packages on the Linux host.
set -euo pipefail
umask 022

book386=$(cd -- "$(dirname -- "$0")" && pwd)
root=$(cd -- "$book386/../.." && pwd)
if [[ $# != 1 ]]; then
    printf 'Usage: %s OUTPUT_DIR\n' "$0" >&2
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

package=fiwix-book386-audio
payload="$scratch/payload"
envelope="$scratch/envelope"
mkdir -p "$envelope"
bash "$book386/build-audio-tools.sh" "$payload/usr/bin"
install -Dm644 "$root/LICENSE" "$payload/usr/share/licenses/$package/LICENSE"

cat > "$scratch/control" <<EOF
Package: $package
Version: $version
Architecture: i386
Maintainer: Fiwix-Book386 contributors
Description: OSS, Covox and OPL3 MIDI playback tools for Fiwix-Book386
URL: https://github.com/bajatechone/Fiwix-Book386

EOF

# FiwixOS uses the tar-based opkg format.
tar --owner=0 --group=0 --numeric-owner -czf "$envelope/data.tar.gz" -C "$payload" .
tar --owner=0 --group=0 --numeric-owner -czf "$envelope/control.tar.gz" -C "$scratch" control
printf '2.0\n' > "$envelope/debian-binary"
archive="${package}_${version}_i386.ipk"
tar --owner=0 --group=0 --numeric-owner -czf "$scratch/$archive" -C "$envelope" .
mv -f -- "$scratch/$archive" "$output/$archive"
printf '%s\n' "$output/$archive"
