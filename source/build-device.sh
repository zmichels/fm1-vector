#!/bin/bash
# Compile and check a private FM-1 image. No MIDI or device access.
set -euo pipefail
src=$(cd "$(dirname "$0")" && pwd -P)
: "${FM1_BASE:?Point FM1_BASE at the pinned recursive fm1-base checkout}"
base=$(cd "$FM1_BASE" && pwd -P)
test "$(git -C "$base" rev-parse HEAD)" = "97bb325e54d1f5a2187228956a350a2416f1c9f7"
test "$(git -C "$base/bsp" rev-parse HEAD)" = "7a9d4da25e966b7635b6282f6da87025a4568e7e"
export FM1B_TRS=1
export JIELI_TOOLCHAIN="${JIELI_TOOLCHAIN:-$base/.toolchain/jieli/toolchain}"
export AC79_SDK="${AC79_SDK:-$base/.toolchain/ac79-sdk}"
test -x "$JIELI_TOOLCHAIN/pi32v2/bin/clang"
test -f "$AC79_SDK/cpu/wl82/tools/uboot.boot"
if [ "$(uname -s)" = Darwin ]; then
    export DYLD_FALLBACK_LIBRARY_PATH="${RHEO_TOOLS:-$HOME/.cache/rheo-web/7.0.5}/fribidi_lib:/opt/homebrew/lib:/usr/local/lib:/usr/lib"
fi
# A narrow staging root avoids sharing home or other sources with a container.
# VECTOR_VM_WORK, if set, is the private pre-mounted work tree of an isolated VM.
if [ -z "${VECTOR_VM_WORK:-}" ]; then
    work=$(mktemp -d)
    trap 'rm -rf "$work"' EXIT
    mkdir -p "$work/base" "$work/app"
    git -C "$base" archive HEAD | tar -xf - -C "$work/base"
    git -C "$base/bsp" archive HEAD | tar -xf - -C "$work/base/bsp"
else
    work="$VECTOR_VM_WORK"
    test -f "$work/base/tools/build.py"
    test -d "$work/app/build"
fi
cp "$src"/app/*.{c,h,toml,tsv,py} "$work/app/"
py="$base/.venv/bin/python"
# All three SDK files must match the framework's recorded release.
"$py" - "$work/base/tools" <<'PY'
import hashlib, os, sys
from pathlib import Path
sys.path.insert(0,sys.argv[1])
from build import SDK_SHA256
for name, expected in SDK_SHA256.items():
    file = Path(os.environ['AC79_SDK']) / 'cpu/wl82/tools' / name
    if hashlib.sha256(file.read_bytes()).hexdigest() != expected:
        sys.exit(f'SDK file mismatch: {name}')
PY
out="${1:-$src/app/build/device}"
mkdir -p "$out"
(cd "$work" && "$py" base/tools/build.py app) 2>&1 | tee "$out/target-build.log"
cp "$work/app/build/vector.fwsc" "$out/Vector-dev4.fwsc"
cp "$work/app/build/"{vector.elf,vector.dis,sizes.json,store_probe.ll} "$out/"
(cd "$out" && shasum -a 256 Vector-dev4.fwsc > SHA256SUMS && cat SHA256SUMS)
if [ -n "${FM1PROBE:-}" ]; then
    "$FM1PROBE" check "$out/Vector-dev4.fwsc" --strict | tee "$out/preflight.txt"
fi
