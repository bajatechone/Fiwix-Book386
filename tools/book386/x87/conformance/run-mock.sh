#!/usr/bin/env bash
set -euo pipefail
base=$(cd "$(dirname "$0")" && pwd); top=$(dirname "$base"); T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
python3 "$base/mock-data.py" "$T/mock-data.inc"
mkdir -p "$T/kernel" "$T/softfloat/source/include"
cp "$top/../../../kernel/math387.inc" "$T/kernel/"; cp "$top/tests/compat386-fixture.c" "$T/kernel/compat386.c"
cp "$top/tests/mock-softfloat/softfloat.h" "$T/softfloat/source/include/"
gcc -O2 -frounding-math -fno-pie -no-pie -Wno-int-to-pointer-cast -DCONFIG_MATH_EMULATION -DCONFIG_MATH_TRANSCENDENTAL -DCONFIG_MATH_NO_BRIDGE -I "$T" -I "$top/tests/mock" -I "$top/tests/mock-softfloat" "$T/kernel/compat386.c" "$base/mock-capture.c" "$top/tests/native-shim.c" -lm -lquadmath -o "$T/mock"
"$T/mock" > "${1:-$base/mock-capture.bin}"
