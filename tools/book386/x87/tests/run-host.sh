#!/usr/bin/env bash
set -euo pipefail
base=$(cd -- "$(dirname -- "$0")" && pwd); top=$(cd -- "$base/../../../.." && pwd); T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
mkdir -p "$T/kernel" "$T/softfloat/source/include"
cp "$base/compat386-fixture.c" "$T/kernel/compat386.c"; cp "$top/kernel/math387.inc" "$T/kernel/"
flags=(-DCONFIG_MATH_NO_BRIDGE -O2 -frounding-math -fno-pie -no-pie -Wno-int-to-pointer-cast -DLITTLEENDIAN=1 -DCONFIG_MATH_EMULATION -DCONFIG_MATH_TRANSCENDENTAL -I "$base/mock")
if [[ $# -eq 2 && $1 == --real ]]; then
    sf=$(realpath "$2")
    mkdir "$T/sfbuild"
    cp "$sf/build/Linux-386-GCC/"{Makefile,platform.h} "$T/sfbuild/"
    cp -a "$sf/source/include/." "$T/softfloat/source/include/"
    # Use the same NaN propagation rules as the i386 kernel build.
    make -s -C "$T/sfbuild" SOURCE_DIR="$sf/source" CC=gcc AR=ar SPECIALIZE_TYPE=8086 -j4
    extra=(-I "$sf/source/include" "$T/sfbuild/softfloat.a" -lm)
    echo 'Testing with actual host Berkeley SoftFloat archive.'
else
    cp "$base/mock-softfloat/softfloat.h" "$T/softfloat/source/include/"
    extra=(-I "$base/mock-softfloat" "$base/native-shim.c" -lm -lquadmath)
    echo 'Testing with a native arithmetic shim.'
fi
gcc "${flags[@]}" "$T/kernel/compat386.c" "$base/test-decoder.c" "${extra[@]}" -o "$T/test"
"$T/test"
echo "Testing optional bridge build as well."
gcc "${flags[@]}" -UCONFIG_MATH_NO_BRIDGE "$T/kernel/compat386.c" "$base/test-decoder.c" "${extra[@]}" -o "$T/test-bridge"
"$T/test-bridge"
python3 "$base/test-runtime.py"

gcc -O2 -I "$base/mock" "$base/test-signal.c" -o "$T/signal"
"$T/signal"
