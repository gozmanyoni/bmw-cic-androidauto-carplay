# Can the H.264 blob be built with GCC instead of TI's compiler?

A feasibility study with a working prototype. **The prototype is not for a car.** The TI build
(`../scripts/dsp_build.sh`) is unchanged and is still the one the stick uses.

## Answer

| Route | Verdict |
|---|---|
| GCC + binutils only | **No-go for the car today.** It builds, links and decodes bit-exactly, but the picture conversion costs 5 to 11 times the cycles and weighted prediction doubles the decoder's. |
| GCC + binutils, four loop-heavy files kept as assembly ("hybrid") | **Conditional go.** 5 to 13 % more core cycles per frame than TI. Needs those four files as committed assembly, and a test in the car. |
| Prebuilt TI blobs reused by CI | **Use this until the hybrid has run in a car.** |

The blocker is one thing: GCC software-pipelines loops only for the C64x+ and later, never for the plain C64x of the
DM642. Everything else (syntax, ABI, addresses, helper routines) is solved in this directory.

"Cycles" here are core cycles from a simulator without caches or memory waits. Real speed can only be shown in the car.

## The five questions

**1. Where do the tools come from?** Fedora packages them; no source build is needed. The `Dockerfile` pins the base image
by digest, `gcc-c6x-linux-gnu-15.2.1-1.fc43` and `binutils-c6x-linux-gnu-2.45-1.fc43`. Debian trixie has none. The
package's `libgcc.a` is C674x code and cannot run on the DM642, so the divide helpers are built from GCC's own
`lib1funcs.S` (pinned by checksum; GPLv3 with the runtime library exception).

**2. Do the C sources compile?** Unmodified, 2 of 22 do. With the small layer here, all 22 do, including the compile-time
struct offset checks the assembly relies on. What they needed:

| TI dependency | Handled by |
|---|---|
| `<c6x.h>` intrinsics | `include/c6x.h`: GCC built-ins where they exist, inline assembly for the rest |
| `near` / `far` | defined away; `-msdata=none` makes all data far, so B14 is never used (checked by `build.sh`) |
| `DATA_ALIGN`, `DATA_SECTION`, `CODE_SECTION`, `FUNC_CANNOT_INLINE` | `ti2gcc.py` turns them into attributes in a copy |
| `CSR = x` | a function (`ti2gcc.py`) |
| `MUST_ITERATE` and other loop hints | ignored |
| interrupt threshold (`-mi2000`) | no counterpart. GCC's worst interrupt latency was not measured |
| far calls | `-mlong-calls` in C; `build.sh` makes veneers for the 8 functions the assembly calls out of reach (TI's linker makes such trampolines itself) |

**3. Do the 12 assembly files assemble?** One does as it is; the other 11 give about 1,055 errors, all syntax or operand
order. `ti2gas.py` translates them mechanically and all 12 then assemble without errors, so no C fallbacks are needed.
`compare_asm.py` finds all 3,978 execute packets the same as TI's; it caught 20 of 20 single-register changes made on
purpose. It does not compare the 156 operands the linker fills in, nor constant tables. One performance difference: TI
pads so that no branch target spans two fetch packets (one cycle each time), GNU as does not.

**4. ABI (TI's COFF ABI against GCC's EABI).**

| | |
|---|---|
| arguments, return values, saved registers, variadic calls | the same for everything found crossing between C, assembly and the car's image |
| C symbol names | COFF has a leading `_`, ELF none: handled by `ti2gas.py` |
| helper routines | `__divi` and so on become `__c6xabi_*`: handled |
| `long` | 40 bits in COFF, 32 in EABI. A text search found no use in `src/` or `shim/` |
| structures by value | passed differently. GCC's `-Waggregate-return` reports none returned; none was seen passed |
| fixed link addresses | `blob_gcc.ld.in`, same load and run addresses as TI's, for all five `IMAGE` values |

Calls into the car's image were checked by reading the code only: no stock DSP image was at hand.

**5. Compared with the TI build** (`IMAGE=2363004`):

| | TI | GCC |
|---|---|---|
| blob | 1,085,728 bytes | 1,085,632 bytes |
| code in SDRAM | 167,520 | 161,152 |
| code in L2 | 46,944 | 45,472 (with `-Os` for two files, else it does not fit) |

All five images link, and pass `wordswap.py`, `blob_patch.py` and the format checks of `cpl/tools/build.py`.

Decoding, in the simulator. All three blobs are **bit-exact with FFmpeg on all seven clips**. Million core cycles per frame:

| Clip | TI | GCC | hybrid |
|---|---|---|---|
| main 800x480, weighted prediction | 10.42 | 20.73 | 10.93 |
| high 800x480, no weighted prediction | 4.91 | 5.62 | 5.55 |
| high 1280x720 | 23.98 | 47.34 | 25.81 |
| high 800x480, 4 slices | 10.48 | 20.67 | 10.98 |
| intra only 800x480 | 12.09 | 13.57 | 13.57 |
| weighted prediction, 3 references | 8.41 | 18.78 | 9.11 |
| 720x404 (cropped) | 6.64 | 14.73 | 7.15 |

Picture conversion and library loops, GCC's cycles over TI's (the hybrid is at x1.0 except for the last two rows):

| Loop | GCC |
|---|---|
| `yuvpack_rows` | x5.3 (repack), x9.6 (full to limited range), x11.1 (BT.709) |
| `hscale` chroma, `hup_tile` | x7, x7.6 |
| `memset`, `memcpy` | x6.3, x1.9 (also in the hybrid) |

With interrupts injected about every 7 and every 97 cycles, all three still decode four clips correctly. Stack use
on the decode path is at most 1,688 bytes (TI), 1,712 (GCC), 1,728 (hybrid).

## A bug in TI's output, found on the way

The first pixel of a row from `hscale_row_y` (Wide mode's scaler, `../shim/c64x/hscale.c`) is wrong in the **TI** blob.
cl6x turns the clamp `if (i < 0) i = 0` in `one_ref` into an unsigned compare, so index -1 reads the last pixel of the
row. In the test, 1280 to 720, pixel 0 was 208 where `hscale_row_ref` on the PC gives 197; GCC's blob gives 197. It is
one column at the left edge. It is not fixed here, and a hybrid that takes cl6x's `hscale.asm` inherits it.

## Not tested

- Anything on hardware: no car, no DM642 board. Caches, SDRAM waits, L1P conflicts and bank conflicts are not simulated,
  and TI's order of the functions in L2 is not reproduced.
- The shim's own entry points, the video output (`rgbout.c`, `pcim.c`), the clock block and calls into the car's image:
  compiled and linked, never run. The simulator calls the decoder and the conversion kernels directly.
- How much of the decoder the seven synthetic x264 clips reach. No CarPlay recording was tried.
- The simulator was written for this study. Its agreement with FFmpeg on the TI blob is the only check of it.
- The `Dockerfile` on x86_64: built on arm64 only; the x86_64 packages exist.

## What is left for the hybrid

1. Get `yuvpack`, `hup`, `hscale` and `c64avc_mc` (weighted prediction) as assembly in the repository: written by hand, or
   cl6x's `-k` output of our own GPL sources. **Check TI's licence before committing compiler output.** `memset` and
   `memcpy` are worth the same treatment. The alternative is a patched GCC with more built-ins, which still would not
   pipeline loops and would need its own compiler build.
2. A rule for keeping that assembly in step with its C source, since CI could not regenerate it.
3. Run the shim's entry points and the output path in the simulator or on the emulator.
4. Bound the longest stretch with interrupts off.
5. Fedora may remove old package builds, so keep a built tools image rather than installing at each CI run.
6. A car test: frame times, long playback, and each supported DSP image that can be reached.

## Running it

```
docker build -t c6x-gcc com/c64avc/gcc
docker run --rm -v "$PWD:/repo:ro" -v "$OUT:/out" -e IMAGE=2363004 c6x-gcc /repo/com/c64avc/gcc/build.sh
docker run --rm -v "$PWD:/repo:ro" -v "$OUT:/out" c6x-gcc python3 /repo/com/c64avc/gcc/sim/prepare.py gcc /out /out/sim
c++ -std=c++17 -O2 -w com/c64avc/gcc/sim/{decode,c64sim}.cpp -o "$OUT/decode"
"$OUT/decode" "$OUT/sim" clip.264 clip.yuv          # clip.yuv: ffmpeg -i clip.264 -pix_fmt yuv420p clip.yuv
```

- Hybrid: add `-e KERNELS_ASM=DIR`, where `DIR` holds cl6x's `-k` output from a TI build (`obj/` there).
- `sim/prepare.py ti DIR OUT` prepares a TI blob; `sim/kernels.cpp` compares the conversion loops of two prepared blobs.
- Clips: H.264 without B frames, e.g. `ffmpeg -f lavfi -i testsrc2=size=800x480 -frames:v 12 -c:v libx264 -bf 0
  -pix_fmt yuv420p clip.264`.
