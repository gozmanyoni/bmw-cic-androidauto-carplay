#!/bin/sh
# Builds with the QNX 6.3.0 SP3 SH4 toolchain in Docker (linux/386), on macOS or Linux.
#
#   tools/qnx630/build.sh                       cpl/tools/build.py (CarPlay)
#   tools/qnx630/build.sh aa                    aa/tools/build.py (Android Auto)
#   tools/qnx630/build.sh cpl --no-blob         arguments after the project go to its build.py
#   CPL_UBIS=1 tools/qnx630/build.sh cpl ...    CarPlay with the public GCC 13 toolchain (cpl/README.md), no QNX SDK needed
#   tools/qnx630/build.sh shell                 a shell with the toolchain on PATH
#
# QNX630_DIR  the tree made by extract_qnx630.py (default ~/qnx630)
# TI_CGT      the TI C6000 7.4.24 tools for the DSP blobs (default ~/ti/c6000_7.4.24 when it has bin/cl6x; Linux
#             installer, run in this container: see cpl/README.md). Without it, use: build.sh cpl --no-blob
#             (aa has no such option: it needs them)
# Passed into the container when set (host directories; ones outside the repository are mounted read-only):
# ICONS_DIR, MFI_DIR, MBEDTLS_DIR, TI_CGT, DSP_BUILD. Output goes to the build.py default inside the repository
# unless you pass --out /cic-repo/<dir>. STAGET=1: the DSP decoder's measuring build (cpl/README.md).
set -e
# The mount point must not occur in any binary: build.py refuses a stick that names its repository directory (a plain
# /src matches lwIP's relative file names).
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
QNX=${QNX630_DIR:-$HOME/qnx630}
IMAGE=qnx630-sh4
UBIS=ghcr.io/ubis/qnx6-sh4-toolchain@sha256:84d34bde358ae10334d38c4f8dbef62e87d48dbfb03b9d2bb9088d48e932ad7a
if [ "${CPL_UBIS:-}" = 1 ]; then
    [ "${1:-cpl}" = cpl ] || { echo "CPL_UBIS=1 is for cpl only" >&2; exit 2; }
elif [ ! -x "$QNX/host/linux/x86/usr/bin/ntosh-gcc-3.3.5" ]; then
    echo "no toolchain in $QNX: python3 tools/qnx630/extract_qnx630.py <6.3.0 SP3 Linux-host ISO>" >&2
    exit 1
fi
if [ "${CPL_UBIS:-}" = 1 ]; then
    :    # docker run fetches it
elif ! docker image inspect "$IMAGE" >/dev/null 2>&1 || [ "$ROOT/tools/qnx630/Dockerfile" -nt "$ROOT/tools/qnx630/.image" ]; then
    docker build --platform linux/386 -t "$IMAGE" "$ROOT/tools/qnx630"
    touch "$ROOT/tools/qnx630/.image"
fi
if [ -z "${TI_CGT:-}" ] && [ -x "$HOME/ti/c6000_7.4.24/bin/cl6x" ]; then
    TI_CGT=$HOME/ti/c6000_7.4.24
fi
what=${1:-cpl}
[ $# -gt 0 ] && shift
envs=""
for v in ICONS_DIR MFI_DIR MBEDTLS_DIR TI_CGT DSP_BUILD; do
    eval "val=\${$v:-}"
    [ -n "$val" ] || continue
    [ -e "$val" ] || { echo "$v=$val does not exist" >&2; exit 1; }
    abs=$(cd "$val" && pwd)
    case "$abs/" in
        "$ROOT"/*) envs="$envs -e $v=/cic-repo${abs#"$ROOT"}" ;;          # inside the repo: already mounted
        *)         envs="$envs -v $abs:/ext/$v:ro -e $v=/ext/$v" ;;  # outside (MFI_DIR...): read-only mount
    esac
done
# aa/tools/build.py looks for the TI tools in C6X_ROOT (it builds its DSP blobs since 1.1.3)
case "$envs" in *" -e TI_CGT="*) c6x=${envs##* -e TI_CGT=}; envs="$envs -e C6X_ROOT=${c6x%% *}" ;; esac
[ -z "${STAGET:-}" ] || envs="$envs -e STAGET=$STAGET"
# the DSP decoder's optimisation switches (com/c64avc/scripts/dsp_build.sh)
for v in C64_OPT_SCAN C64_OPT_L1P; do
    eval "val=\${$v:-}"
    [ -z "$val" ] || envs="$envs -e $v=$val"
done
tty="-i"; [ -t 0 ] && tty="-it"
case "$what" in
    cpl|aa) set -- python3 "$what/tools/build.py" "$@" ;;
    shell)  set -- bash ;;
    *)      echo "usage: $0 [cpl|aa|shell] [build.py arguments]" >&2; exit 2 ;;
esac
if [ "${CPL_UBIS:-}" = 1 ]; then
    # shellcheck disable=SC2086
    exec docker run --rm $tty --platform linux/amd64 -v "$ROOT:/cic-repo" -w /cic-repo -e CPL_UBIS=1 $envs "$UBIS" "$@"
fi
# shellcheck disable=SC2086
exec docker run --rm $tty --platform linux/386 -v "$QNX:/opt/qnx630:ro" -v "$ROOT:/cic-repo" -w /cic-repo $envs "$IMAGE" "$@"
