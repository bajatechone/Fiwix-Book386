#!/usr/bin/env bash
# Build the Book386 reference emulator into a project-local installation.
set -euo pipefail

if [[ $# != 1 ]]; then
    printf 'Usage: %s BUILD_ROOT\n' "$0" >&2
    exit 1
fi
for tool in git cmake ninja; do
    if ! command -v "$tool" >/dev/null; then
        printf '%s is missing. Run make install-86box first.\n' "$tool" >&2
        exit 1
    fi
done

# 86Box 7.0 development revision used to verify the existing bootable preview.
emulator_revision=d5bd34e6ab4f6e7ae22b818550153fb71ffc3e62
# Pin a ROM set from the same development period.
rom_revision=04c9e2cd5d6e4972bbaa496ec44340d24799a048
profile="$(dirname -- "$0")/86box-book386.cfg"
mkdir -p "$1"
workspace=$(cd -- "$1" && pwd)
source_dir="$workspace/source"
build_dir="$workspace/obj"
prefix="$workspace/install"

# Publish a checkout only once the fetch and checkout are complete.
fetch_revision() {
    local repo=$1 revision=$2 destination=$3 temporary
    if [[ -d $destination/.git ]]; then
        if [[ $(git -C "$destination" rev-parse HEAD) == "$revision" ]]; then
            return
        fi
        printf '%s is not at the expected revision %s\n' "$destination" "$revision" >&2
        return 1
    elif [[ -e $destination || -L $destination ]]; then
        printf 'Refusing to replace %s\n' "$destination" >&2
        return 1
    fi
    temporary=$(mktemp -d "$workspace/.clone.XXXXXX")
    if ! git init -q "$temporary/checkout" ||
       ! git -C "$temporary/checkout" fetch --depth 1 -- "$repo" "$revision" ||
       ! git -C "$temporary/checkout" checkout --detach FETCH_HEAD ||
       ! mv -T -- "$temporary/checkout" "$destination"; then
        rm -rf -- "$temporary"
        return 1
    fi
    rmdir -- "$temporary"
}

fetch_revision https://github.com/86Box/86Box.git "$emulator_revision" "$source_dir"
cmake -S "$source_dir" -B "$build_dir" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DDEV_BRANCH=ON -DUSE_QT6=ON \
    -DCMAKE_INSTALL_PREFIX="$prefix"
cmake --build "$build_dir" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-$(nproc)}"
cmake --install "$build_dir"

# 86Box looks for ROMs in a roms directory beside its executable.
fetch_revision https://github.com/86Box/roms.git "$rom_revision" "$prefix/bin/roms"
install -Dm644 "$profile" "$prefix/share/fiwix-book386/86box-book386.cfg"
printf '86Box: %s\nROMs: %s\n' "$prefix/bin/86Box" "$prefix/bin/roms"
