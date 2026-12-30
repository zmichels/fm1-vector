#!/bin/bash
# Host only. Never opens a MIDI port or starts a target toolchain.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${FM1_BASE:?Set FM1_BASE to the pinned fm1-base checkout}"
export PYTHONDONTWRITEBYTECODE=1
if [ "$(uname -s)" = Darwin ]; then
    export DYLD_FALLBACK_LIBRARY_PATH="${RHEO_TOOLS:-$HOME/.cache/rheo-web/7.0.5}/fribidi_lib:/opt/homebrew/lib:/usr/local/lib:/usr/lib"
fi
py="$FM1_BASE/.venv/bin/python"
"$py" "$FM1_BASE/tools/build.py" app --host
"$py" tests/check.py
# In the full project, exercise the same app engine against the independent
# browser reference tests. A standalone app checkout can use VECTOR_PANEL.
panel="${VECTOR_PANEL:-../../../vector-panel}"
if [[ -f "$panel/test.c" ]]; then
    args=(-std=c11 -Wall -Wextra -Werror -O2 -ffp-contract=off -I"$FM1_BASE/include" -Iapp)
    out=app/build/test
    cp "$panel"/{test.c,axes_test.c,solids_test.c,motion_test.c,fm1_audio.c} "$out/"
    "${CC:-cc}" "${args[@]}" -DVECTOR_FM1 "$out/test.c" app/vector.c app/motion.c app/bank.c "$out/fm1_audio.c" -lm -o "$out/engine"
    "$out/engine"
    "${CC:-cc}" "${args[@]}" -DVECTOR_FM1 "$out/axes_test.c" app/vector.c app/motion.c app/bank.c -lm -o "$out/axes-check"
    "$out/axes-check"
    "${CC:-cc}" "${args[@]}" "$out/solids_test.c" -lm -o "$out/solids"
    "$out/solids"
    "${CC:-cc}" "${args[@]}" "$out/motion_test.c" app/motion.c -lm -o "$out/motion"
    "$out/motion"
fi
