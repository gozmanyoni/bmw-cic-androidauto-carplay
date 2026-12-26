# Can the H.264 blob be built with GCC instead of TI's compiler?

A feasibility study that became a working build. **It has run in one car, for a few minutes** ([below](#in-the-car)). The TI build
(`../scripts/dsp_build.sh`) is unchanged and is still the one the stick uses.

## Answer

**Yes, without anything from TI.** GCC and binutils build the blob, and the loops GCC cannot pipeline are in `kernels/`,
written by us. In the simulator the result is bit-exact and about as fast as TI's build: between 12-14 % more core cycles
per frame (intra only; no weighted prediction) and 23-30 % fewer (weighted prediction). In the car it
works and is no faster than TI's. Until it has had a long drive, CI should reuse prebuilt TI blobs.

"Cycles" here are core cycles from a simulator without caches or memory waits. Real speed can only be shown in the car.

## The hand-written loops

GCC software-pipelines loops only for the C64x+ and later, never for the plain C64x of the DM642. Compiled from C, the
picture conversion took 5 to 11 times TI's cycles and weighted prediction doubled the decoder's. So those loops are assembly:

| File in `kernels/` | What |
|---|---|
| `gen_la.py` | the loop bodies: which C64x instructions, written by hand from our C, without registers, units or order |
| `sched.cpp` | our scheduler: overlaps the iterations and picks cycles, units and registers |
| `kernels.s` | its output, 25 loops, committed. `make.sh` makes it again (about half a minute) |
| `glue.py` | puts them into the copies of the C that this build compiles |
| `check.py` | checks `kernels.s` against the DSP's resource rules, independently of the scheduler |

The C stays the definition. `glue.py` holds a hash of the C each loop was written from, so the build stops when somebody
changes that C and not the loop. No TI compiler output is used.

| Loop | Cycles per iteration: TI | here |
|---|---|---|
| repack (`rp_*`), 16 pixels | 6 | 6 |
| full to limited range (`fl_*`), 16 pixels | 10 | 9 |
| BT.709 matrix (`gx_*`), 16 pixels | 15 | 15 or 16 |
| `hup` | 10 | 10 |
| `hscale` luma, chroma | 3, 4 | 3, 3 |
| weighted prediction | 6 (a pixel), 7 (a CbCr pair) | 7 (16 bytes), 4 (8 or 4 bytes) |

A loop runs with interrupts off, for at most about 1,700 cycles; TI's build allows itself 2,000.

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
| interrupt threshold (`-mi2000`) | the loops of `kernels/` are bounded by their callers. The latency of GCC's own code was not measured |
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
| code in SDRAM | 167,520 | 191,200 |
| code in L2 | 46,944 | 45,472 (with `-Os` for two files, else it does not fit) |

All five images link, and pass `wordswap.py`, `blob_patch.py` and the format checks of `cpl/tools/build.py`.

Decoding, in the simulator. All blobs are **bit-exact with FFmpeg on all seven clips**. Million core cycles per frame:

| Clip | TI | GCC with `kernels/` | GCC, C only |
|---|---|---|---|
| main 800x480, weighted prediction | 10.42 | 7.57 | 20.73 |
| high 800x480, no weighted prediction | 4.91 | 5.62 | 5.62 |
| high 1280x720 | 23.98 | 18.52 | 47.34 |
| high 800x480, 4 slices | 10.48 | 7.73 | 20.67 |
| intra only 800x480 | 12.09 | 13.56 | 13.57 |
| weighted prediction, 3 references | 8.41 | 5.91 | 18.78 |
| 720x404 (cropped) | 6.64 | 4.65 | 14.73 |

Picture conversion and library loops, cycles over TI's:

| Loop | with `kernels/` | C only |
|---|---|---|
| `yuvpack_rows` | x1.0 | x5.3 (repack) to x11.1 (BT.709) |
| `hscale` luma, chroma row | x1.1, x0.9 | chroma x7 |
| `hup_tile` | x1.1 | x7.6 |
| `memset`, `memcpy` (1,500 bytes) | x1.4, x1.2 | x6.3, x1.9 |
| the scalers' tables, once per picture size | x1.9 to x2.6 | not measured apart |

`sim/loops.cpp` compares the loops with the compiled C on 2,400 cases a run: every byte order and conversion, broken widths,
runs shorter than the overlap, weights and offsets at their limits. Six runs, three of them with interrupts every 7, 31 and
97 cycles, show no difference; five faults put into `kernels.s` on purpose were all caught.

With interrupts injected about every 7 and every 97 cycles, the blobs still decode four clips
correctly. Stack use on the decode path is at most 1,688 bytes (TI), 1,752 (GCC with `kernels/`).

## A bug in TI's output, found on the way

The first pixel of a row from `hscale_row_y` (Wide mode's scaler, `../shim/c64x/hscale.c`) is wrong in the **TI** blob.
cl6x turns the clamp `if (i < 0) i = 0` in `one_ref` into an unsigned compare, so index -1 reads the last pixel of the
row. In the test, 1280 to 720, pixel 0 was 208 where `hscale_row_ref` on the PC gives 197; GCC's blob gives 197. It is
one column at the left edge. Not fixed on this branch; commit 89e3d92 (`claude/elegant-kare-a69be6`) fixes it for the TI build.

## In the car

2026-12-26, DSP image 2363004 (HmiMain B1107-501-1123S), blob fnv 0xa90c823e, about 2.5 minutes of pictures in Balanced
and Sharp, from the car's own logs. No decode errors, no DSP stall, no wrong bytes. Decode time in ms by size of the coded
picture (`avc: dk`), 800x320; windows that span a change of mode are left out. Different use, so not the same pictures:

| Blob, session | < 3 KB | 3-8 KB | 8-30 KB | >= 30 KB | Conversion with widening | Shown/s |
| --- | --- | --- | --- | --- | --- | --- |
| TI, short session of 25 Dec | 5.6 | 7.9 | 14.1 | 27.7 | 6.7 | 27.6 |
| TI, long session of 26 Dec | 6.0 | 7.2 | 14.5 | 25.3 | 6.9 | 29.8 |
| GCC | 5.9 | 7.6 | 14.7 | 29.7 | 7.5 | 26.5 |

So about the same for ordinary pictures, slower for the largest (7-17 %) and in the conversion (about 10 %). The gain with
weighted prediction in the simulator does not show. Sharp has no comparable TI session.

## Not tested

- Long playback, and any other car or DSP image. In the simulator: caches, SDRAM waits, L1P conflicts and bank conflicts are not simulated,
  and TI's order of the functions in L2 is not reproduced.
- In the simulator, the shim's own entry points, the video output (`rgbout.c`, `pcim.c`), the clock block and calls into the car's image:
  not run there (the car ran them). The simulator calls the decoder and the conversion kernels directly.
- How much of the decoder the seven synthetic x264 clips reach. No CarPlay recording was tried.
- The simulator was written for this study. Its agreement with FFmpeg on the TI blob is the only check of it.
- The hand-written loops on a DSP. The simulator and `check.py` know the DSP's rules only as we read them in its manual.
- The `Dockerfile` on x86_64: built on arm64 only; the x86_64 packages exist.

## What is left

1. A longer car test: the same route with both blobs, long playback, and each supported DSP image that can be reached.
2. Run the shim's entry points and the output path in the simulator or on the emulator.
3. Bound the longest stretch with interrupts off in GCC's own code.
4. Fedora may remove old package builds, so keep a built tools image rather than installing at each CI run.

## Running it

```
docker build -t c6x-gcc com/c64avc/gcc
docker run --rm -v "$PWD:/repo:ro" -v "$OUT:/out" -e IMAGE=2363004 c6x-gcc /repo/com/c64avc/gcc/build.sh
docker run --rm -v "$PWD:/repo:ro" -v "$OUT:/out" c6x-gcc python3 /repo/com/c64avc/gcc/sim/prepare.py gcc /out /out/sim
c++ -std=c++17 -O2 -w com/c64avc/gcc/sim/{decode,c64sim}.cpp -o "$OUT/decode"
"$OUT/decode" "$OUT/sim" clip.264 clip.yuv          # clip.yuv: ffmpeg -i clip.264 -pix_fmt yuv420p clip.yuv
```

- `-e C_LOOPS=1` leaves out `kernels/`. `sim/loops.cpp` compares such a blob with a normal one.
- `-e KERNELS_ASM=DIR` takes four files from cl6x's `-k` output instead, for comparing. Do not publish that blob.
- `sim/prepare.py ti DIR OUT` prepares a TI blob; `sim/kernels.cpp` compares the conversion loops of two prepared blobs.
- Clips: H.264 without B frames, e.g. `ffmpeg -f lavfi -i testsrc2=size=800x480 -frames:v 12 -c:v libx264 -bf 0
  -pix_fmt yuv420p clip.264`.
