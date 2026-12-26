#!/usr/bin/env bash
# PROTOTYPE: builds the H.264 blob with GCC and GNU binutils instead of TI's tools. NOT tested in a car: see README.md here.
# The TI build (scripts/dsp_build.sh) is not touched and stays the one the stick uses.
#
#   docker build -t c6x-gcc com/c64avc/gcc
#   docker run --rm -v "$PWD:/repo:ro" -v "$OUT:/out" -e IMAGE=2363004 c6x-gcc /repo/com/c64avc/gcc/build.sh
#
# KERNELS_ASM=DIR takes the four files whose loops need software pipelining (yuvpack, hup, hscale, c64avc_mc) as
# assembly from DIR instead: cl6x -k writes them (TI build: $BUILD/dsp*-c64avc/obj). An experiment, see README.md.
# C_LOOPS=1 leaves out the hand-written loops of kernels/ and compiles their C, for comparison.
# Output: /out/{blob.elf, blob.bin, blob.map, obj/}. IMAGE as in scripts/dsp_build.sh.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT=${OUT:-/out}
P=${CROSS:-c6x-linux-gnu-}
IMAGE=${IMAGE:-2356132}
# IMAGE=any: one blob for every DSP image. The addresses in BMW's image are symbols (shim_image_any.h); the linker keeps
# their relocations and anyblob.py packs both into h264blob_any.bin, which dspload fits to the car's image. For the link
# they get the values of FIT (default 2363004): blob.bin is the blob for that image, as dspload must make it.
SYMS=()
case "$IMAGE" in
any) ORG=0x819f70e0; LEN=0x00108f20; IMGP=-DIMG_ANY_IMAGE
    mapfile -t SYMS < <(python3 "$ROOT/gcc/anyblob.py" defsyms "${FIT:-2363004}"); SYMS+=(--emit-relocs) ;;
2356132) ORG=0x819f30e0; LEN=0x0010cf20; IMGP= ;;
2363004|2362340|2362232|2026684) ORG=0x819f70e0; LEN=0x00108f20; IMGP=-DIMG_$IMAGE ;;
*) echo "build.sh: unknown IMAGE $IMAGE" >&2; exit 1 ;;
esac
O=$OUT/obj
rm -rf "$O"; mkdir -p "$O"
# -mno-dsbt -fno-pic: the package defaults to uClinux shared-library code. -msdata=none: far data, never B14, as
# --mem_model:data=far. -mlong-calls: code runs in L2 and in SDRAM, too far apart for a B.
CF=(-march=c64x -mlittle-endian -mno-dsbt -fno-pic -msdata=none -mlong-calls ${OPT:--O2 -fno-guess-branch-probability -fno-tree-ter -fno-tree-sink} -std=gnu99 -ffreestanding
    -fno-tree-loop-distribute-patterns -ffunction-sections -fdata-sections -Wall -Wno-unknown-pragmas
    -Dfar= -Dnear= -include c6x.h -DC64_OPT_SCAN -DNDEBUG $IMGP
    -I"$ROOT/gcc/include" -I"$ROOT/src" -I"$ROOT/shim" -I"$ROOT/shim/c64x" ${EXTRA_CFLAGS:-})
AF=(-march=c64x -mlittle-endian)

asm() {     # $O/$1.s -> $O/$1.o; ALIGN: see align.py ("none": as it is)
    if [ "${ALIGN:-}" = none ]; then "${P}as" "${AF[@]}" "$O/$1.s" -o "$O/$1.o"; return; fi
    python3 "$ROOT/gcc/align.py" ${ALIGN:-} "$O/$1.s" "$O/$1.p" && "${P}as" "${AF[@]}" "$O/$1.p" -o "$O/$1.o"
}
own() {     # options of one file
    case "$1" in
    c64avc_deblk) echo "${DBK_OPT:--fno-gcse -fno-tree-pre -fno-tree-ch -fno-ivopts}" ;;
    c64avc_cabac) echo "${CAB_OPT:--Os}" ;;
    c64avc_mc) echo "${MC_OPT:-}" ;;
    esac
}
one() {     # source -> object
    local s=$1 b
    b=$(basename "${s%.*}")
    if [ -n "${KERNELS_ASM:-}" ] && [[ $b =~ ^(yuvpack|hup|hscale|c64avc_mc)$ ]]; then
        python3 "$ROOT/gcc/ti2gas.py" "$KERNELS_ASM/$b.asm" "$O/$b.s" && "${P}as" "${AF[@]}" "$O/$b.s" -o "$O/$b.o"
        return
    fi
    case "$s" in
    *.asm) python3 "$ROOT/gcc/ti2gas.py" "$s" "$O/$b.s" && asm "$b" ;;
    *.c)   python3 "$ROOT/gcc/ti2gcc.py" $([ -n "${KERNELS_ASM:-}${C_LOOPS:-}" ] || echo -k) "$s" "$O/$b.c" && 
           # (own: at -O2 the CABAC file is too big for L2, and the deblocking without its options)
           "${P}gcc" "${CF[@]}" $(own "$b") -S "$O/$b.c" -o "$O/$b.s" && asm "$b" ;;
    esac
}
python3 "$ROOT/gcc/ti2gcc.py" "$ROOT/src/c64avc_internal.h" "$O/c64avc_internal.h"
pids=()
[ -n "${KERNELS_ASM:-}${C_LOOPS:-}" ] || "${P}as" "${AF[@]}" "$ROOT/gcc/kernels/kernels.s" -o "$O/kernels.o"
for s in "$ROOT"/src/*.c "$ROOT"/src/c64x/*.asm "$ROOT"/shim/*.c "$ROOT"/shim/c64x/*.c "$ROOT"/shim/blob/*.c \
         "$ROOT"/gcc/libc_gcc.c; do
    [ "$(basename "$s")" = c64avc_timing.c ] && continue
    one "$s" & pids+=($!)
    if [ ${#pids[@]} -ge 6 ]; then wait "${pids[0]}"; pids=("${pids[@]:1}"); fi
done
for f in divsi3 modsi3 udivsi3 umodsi3 udivmodsi4 divmodsi4 strasgi; do
    "${P}gcc" -march=c64x -mno-dsbt -fno-pic -xassembler-with-cpp -DL_$f -c /opt/c6x/lib1funcs.S -o "$O/lib_$f.o" &
    pids+=($!)
done
for p in "${pids[@]}"; do wait "$p"; done

# asm6x's linker makes "trampolines" for a B out of reach (+-4 MiB); GNU ld does not. Find the C functions the assembly
# (in L2) calls that lie outside it, and give the assembly a veneer in L2 instead. B31 is free for that in the ABI.
order() { awk -v r="$1" '$1==r{printf "*%s(%s) ", $2, $3}' "${LAYOUT:-$ROOT/gcc/layout.txt}"; }
sed "s/@ORG@/$ORG/; s/@LEN@/$LEN/; s|@HOT@|$(order hot)|; s|@HOT2@|$(order hot2)|; s|@TEXT@|$(order text)|" "$ROOT/gcc/blob_gcc.ld.in" > "$OUT/blob.ld"
link() { "${P}ld" --no-warn-rwx-segments --gc-sections "${SYMS[@]}" -T "$OUT/blob.ld" -Map "$OUT/ld.map" "$@" "$O"/*.o -o "$OUT/blob.elf"; }
link --noinhibit-exec > "$OUT/link1.log" 2>&1 || true
far=$(python3 - "$OUT/link1.log" <<'PY'
import re, sys
print(' '.join(sorted(set(re.findall(r'truncated to fit: R_C6000_PCR_S\d+ against (?:undefined )?symbol .(\w+)',
                                     open(sys.argv[1]).read())))))
PY
)
if [ -n "$far" ]; then
    echo "veneers: $far"
    {
        echo '        .section .c64avc_hot.veneers,"ax",@progbits'
        for f in $far; do
            printf '        .global __far_%s\n__far_%s:\n' "$f" "$f"
            printf '        mvkl .s2 %s, b31\n        mvkh .s2 %s, b31\n        b .s2 b31\n        nop 5\n' "$f" "$f"
        done
    } > "$O/veneers.s"
    asms=("$ROOT"/src/c64x/*.asm)
    [ -z "${KERNELS_ASM:-}" ] || asms+=("$KERNELS_ASM"/{yuvpack,hup,hscale,c64avc_mc}.asm)
    for a in "${asms[@]}"; do
        b=$(basename "${a%.*}")
        # shellcheck disable=SC2086
        python3 "$ROOT/gcc/ti2gas.py" "$a" "$O/$b.s" $(printf -- '-F %s ' $far)
        asm "$b"
    done
    "${P}as" "${AF[@]}" "$O/veneers.s" -o "$O/veneers.o"
fi
link

"${P}objcopy" -O binary --gap-fill 0 "$OUT/blob.elf" "$OUT/blob.bin"
"${P}objdump" -d "$OUT/blob.elf" > "$OUT/blob.dis"
if grep -qiE '\bb14\b|\bsploop' "$OUT/blob.dis"; then echo "ERROR: B14 or SPLOOP in the blob" >&2; exit 1; fi
end=$("${P}nm" "$OUT/blob.elf" | awk '$3=="blob_end"{print $1}')
echo "blob $ORG..0x$end = $(stat -c %s "$OUT/blob.bin") bytes"
# the one line cpl/tools/build.py reads from TI's map
printf 'ENTRY POINT SYMBOL: "_blob_header"  address: %s\n' "${ORG#0x}" > "$OUT/blob.map"
"${P}size" -A "$OUT/blob.elf"
[ "$IMAGE" != any ] || python3 "$ROOT/gcc/anyblob.py" pack "$OUT/blob.elf" "$OUT/blob.bin" "$OUT/h264blob_any.bin"
