#!/bin/bash
# Isolated web + host build tools. Requires Git, uv, Python 3, curl and a C compiler.
# Usage: bash setup-web.sh [directory]; then source that directory's env.sh.
# This does not include the target firmware toolchain and never accesses hardware.
set -e
toolroot=${1:-"$HOME/.cache/rheo-web/7.0.5"}
mkdir -p "$toolroot"
cd "$toolroot"
toolroot=$(pwd -P)
checkout() {
    local name="$1" url="$2" rev="$3"
    if [ ! -d "$name/.git" ]; then
        git init -q "$name"
        git -C "$name" remote add origin "$url"
        git -C "$name" fetch --quiet --depth 1 origin "$rev"
        git -C "$name" checkout -q --detach FETCH_HEAD
    fi
    if [ "$(git -C "$name" rev-parse HEAD)" != "$rev" ]; then
        echo "Unexpected checkout at $name; choose a fresh build-tools directory." >&2
        exit 1
    fi
}
if [ "$(uname -s)" = Darwin ] && [ -d /Library/Developer/CommandLineTools ]; then
    export DEVELOPER_DIR=/Library/Developer/CommandLineTools
fi
checkout fm1-base https://github.com/tidelands/fm1-base.git 97bb325e54d1f5a2187228956a350a2416f1c9f7
git -C fm1-base submodule update --init --depth 1
(cd fm1-base && uv sync --frozen --python 3.13)
checkout emsdk https://github.com/emscripten-core/emsdk.git 8a318c8b9a41a21936328f0fdff3498d46b7b518
python3 emsdk/emsdk.py install 7.0.5
python3 emsdk/emsdk.py activate 7.0.5
# Pillow's raqm backend needs native FriBiDi to rasterize the fonts. Use a
# local standalone bottle on Apple Silicon without installing anything globally.
if [ "$(uname -s)-$(uname -m)" = Darwin-arm64 ] && [ ! -d fribidi_lib ]; then
    hash=ae519b32a32cdee65b95c9f89bbe6d0ad995de5d4e0431f7486e055ffec9ad66
    curl -fLsS "https://ghcr.io/v2/homebrew/core/fribidi/blobs/sha256:$hash" -H 'Authorization: Bearer QQ==' -o fribidi.tar.gz
    echo "$hash  fribidi.tar.gz" | shasum -a 256 -c -
    tar -xf fribidi.tar.gz
    ln -s fribidi/1.0.18/lib fribidi_lib
fi
printf 'export RHEO_TOOLS=%q\n' "$toolroot" > env.sh
cat >>env.sh <<'ENV'
export FM1_BASE="$RHEO_TOOLS/fm1-base"
if [ "$(uname -s)" = Darwin ]; then
    if [ -d /Library/Developer/CommandLineTools ]; then
        export DEVELOPER_DIR=/Library/Developer/CommandLineTools
        export CC="$DEVELOPER_DIR/usr/bin/clang"
        export SDKROOT="$DEVELOPER_DIR/SDKs/MacOSX.sdk"
    fi
    export DYLD_FALLBACK_LIBRARY_PATH="$RHEO_TOOLS/fribidi_lib:/opt/homebrew/lib:/usr/local/lib:/usr/lib"
fi
export EMSDK_QUIET=1
source "$RHEO_TOOLS/emsdk/emsdk_env.sh"
export PATH="$FM1_BASE/.venv/bin:$(dirname "$EMSDK_NODE"):$PATH"
ENV
echo "Ready. Run source \"$toolroot/env.sh\""
