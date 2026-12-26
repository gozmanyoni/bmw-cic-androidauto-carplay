#!/bin/sh
# Builds CarPlay's stick with GCC only, in Docker, on macOS or Linux. Nothing else is needed: no QNX SDK, no TI tools.
#
#   ICONS_DIR=/path/to/icons tools/build.sh             the DSP decoder where it is stale, then cpl/tools/build.py
#   ICONS_DIR=/path/to/icons tools/build.sh --no-blob   without the decoder; arguments go to build.py
#   tools/build.sh dsp                                  the decoder only
#
# ICONS_DIR, MFI_DIR and MBEDTLS_DIR are passed on (directories outside the repository are mounted read-only). DSP_BUILD: where the
# decoder's blobs are built, default build/dsp. STAGET=1: the decoder's measuring build (cpl/README.md), in build/dsp-staget.
# Output goes to cpl/out unless you pass --out /cic-repo/<dir>.
set -eu
# The mount point must not occur in any binary: build.py refuses a stick that names its repository directory (a plain
# /src matches lwIP's relative file names).
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SH4=ghcr.io/ubis/qnx6-sh4-toolchain@sha256:84d34bde358ae10334d38c4f8dbef62e87d48dbfb03b9d2bb9088d48e932ad7a
C6X=c6x-gcc
SRC=$ROOT/com/c64avc
STAGET=${STAGET:-0}
if [ -z "${DSP_BUILD:-}" ]; then
    DSP_BUILD=$ROOT/build/dsp
    [ "$STAGET" != 1 ] || DSP_BUILD=$ROOT/build/dsp-staget
fi

blobs=1
for a in "$@"; do [ "$a" != --no-blob ] || blobs=0; done
if [ $blobs = 1 ]; then
    mkdir -p "$DSP_BUILD"
    DSP_BUILD=$(cd "$DSP_BUILD" && pwd)
    ready=0
    for image in 2356132 2363004 2362340 2362232 2026684; do
        d=dsp-$image-c64avc
        [ $image != 2356132 ] || d=dsp-c64avc
        blob=$DSP_BUILD/$d/blob.bin
        if [ -f "$blob" ] && [ -z "$(find "$SRC/src" "$SRC/shim" "$SRC/gcc" -type f -newer "$blob" ! -path '*/__pycache__/*' ! -name '*.md')" ]; then
            continue
        fi
        [ $ready = 1 ] || { docker build -q -t $C6X "$SRC/gcc"; ready=1; }
        echo "== DSP decoder for image $image"
        mkdir -p "$DSP_BUILD/$d"
        if ! docker run --rm -v "$ROOT:/cic-repo:ro" -v "$DSP_BUILD/$d:/out" -e IMAGE=$image -e STAGET="$STAGET" \
            -e PYTHONDONTWRITEBYTECODE=1 $C6X /cic-repo/com/c64avc/gcc/build.sh > "$DSP_BUILD/$d/build.log" 2>&1; then
            tail -20 "$DSP_BUILD/$d/build.log" >&2
            [ ! -f "$blob" ] || mv "$blob" "$blob.failed"        # never taken for a good one
            exit 1
        fi
    done
fi
[ "${1:-}" != dsp ] || exit 0

# docker's options are put before the image and the command, one by one
set -- "$SH4" python3 cpl/tools/build.py "$@"
for v in ICONS_DIR MFI_DIR MBEDTLS_DIR DSP_BUILD; do
    eval "val=\${$v:-}"
    [ -n "$val" ] || continue
    if [ ! -e "$val" ]; then
        [ $v != DSP_BUILD ] || continue             # --no-blob, and none built yet
        echo "$v=$val does not exist" >&2
        exit 1
    fi
    abs=$(cd "$val" && pwd)
    case "$abs/" in
        "$ROOT"/*) set -- -e "$v=/cic-repo${abs#"$ROOT"}" "$@" ;;          # inside the repo: already mounted
        *)         set -- -v "$abs:/ext/$v:ro" -e "$v=/ext/$v" "$@" ;;
    esac
done
tty=-i
[ ! -t 0 ] || tty=-it
exec docker run --rm $tty --platform linux/amd64 -v "$ROOT:/cic-repo" -w /cic-repo -e STAGET="$STAGET" "$@"
