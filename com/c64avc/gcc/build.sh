#!/usr/bin/env bash
# Builds the H.264 blob with GCC and GNU binutils: see README.md here. tools/build.sh runs this.
#
#   docker build -t c6x-gcc com/c64avc/gcc
#   docker run --rm -v "$PWD:/repo:ro" -v "$OUT:/out" c6x-gcc /repo/com/c64avc/gcc/build.sh
#
# STAGET=1: the measuring build with the decoder's stage times in the log ("avc: tm" lines, src/c64avc_timing.h).
# C_LOOPS=1 leaves out the hand-written loops of kernels/ and compiles their C, for comparison.
# Output: /out/{h264blob_any.bin, blob.elf, blob.bin, obj/}.
# h264blob_any.bin is for every DSP image: the addresses in BMW's image are symbols (shim_image_any.h), the linker keeps their
# relocations, and anyblob.py packs both. dspload fits it to the car's image. For the link the symbols get the values of FIT (default
# 2363004, any size of a shim_image_<size>.h): blob.bin is the blob for that image, as dspload must make it.
# Its place: 0x819f70e0, behind the last section of every known image (they end at 0x819f3960 or below).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT=${OUT:-/out}
P=${CROSS:-c6x-linux-gnu-}
ORG=0x819f70e0; LEN=0x00108f20
mapfile -t SYMS < <(python3 "$ROOT/gcc/anyblob.py" defsyms "${FIT:-2363004}")
[ ${#SYMS[@]} -gt 0 ] || { echo "build.sh: no addresses for image ${FIT:-2363004}" >&2; exit 1; }
SYMS+=(--emit-relocs)
TM=; [ "${STAGET:-0}" != 1 ] || TM=-DC64_STAGE_TIMING
TMA=${TM:+-D C64_STAGE_TIMING}
O=$OUT/obj
rm -rf "$O"; mkdir -p "$O"
# -mno-dsbt -fno-pic: the package defaults to uClinux shared-library code. -msdata=none: far data, never B14, as
# --mem_model:data=far. -mlong-calls: code runs in L2 and in SDRAM, too far apart for a B.
CF=(-march=c64x -mlittle-endian -mno-dsbt -fno-pic -msdata=none -mlong-calls ${OPT:--O2 -fno-guess-branch-probability -fno-tree-ter -fno-tree-sink} -std=gnu99 -ffreestanding
    -fno-tree-loop-distribute-patterns -ffunction-sections -fdata-sections -Wall -Wno-unknown-pragmas
    -Dfar= -Dnear= -include c6x.h -DC64_OPT_SCAN -DNDEBUG $TM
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
    case "$s" in
    *.asm) python3 "$ROOT/gcc/ti2gas.py" "$s" "$O/$b.s" $TMA && asm "$b" ;;
    *.c)   python3 "$ROOT/gcc/ti2gcc.py" $([ -n "${C_LOOPS:-}" ] || echo -k) "$s" "$O/$b.c" &&
           # (own: at -O2 the CABAC file is too big for L2, and the deblocking without its options)
           "${P}gcc" "${CF[@]}" $(own "$b") -S "$O/$b.c" -o "$O/$b.s" && asm "$b" ;;
    esac
}
python3 "$ROOT/gcc/ti2gcc.py" "$ROOT/src/c64avc_internal.h" "$O/c64avc_internal.h"
pids=()
[ -n "${C_LOOPS:-}" ] || "${P}as" "${AF[@]}" "$ROOT/gcc/kernels/kernels.s" -o "$O/kernels.o"
for s in "$ROOT"/src/*.c "$ROOT"/src/c64x/*.asm "$ROOT"/shim/*.c "$ROOT"/shim/c64x/*.c "$ROOT"/shim/blob/*.c \
         "$ROOT"/gcc/libc_gcc.c; do
    [ "$(basename "$s")" = c64avc_timing.c ] && [ -z "$TM" ] && continue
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
    for a in "$ROOT"/src/c64x/*.asm; do
        b=$(basename "${a%.*}")
        # shellcheck disable=SC2086
        python3 "$ROOT/gcc/ti2gas.py" "$a" "$O/$b.s" $TMA $(printf -- '-F %s ' $far)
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
"${P}size" -A "$OUT/blob.elf"
python3 "$ROOT/gcc/anyblob.py" pack "$OUT/blob.elf" "$OUT/blob.bin" "$OUT/h264blob_any.bin"
