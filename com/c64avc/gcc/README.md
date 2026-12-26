# Can the H.264 blob be built with GCC instead of TI's compiler?

A feasibility study that became a working build. **It has run in one car, for a few minutes**
([below](#in-the-car)), as a blob for that car's image. CarPlay's stick now carries this build as one blob for every image
(`IMAGE=any`, see [../README.md](../README.md#building-the-blob)); in that form it has not run in a car.

## Answer

**Yes, without anything from TI.** GCC and binutils build the blob, and the loops GCC cannot pipeline are in `kernels/`,
written by us. In the simulator the result is bit-exact and, with estimated cache misses, a little faster than TI's build:
0-6 % without weighted prediction, about 30 % with it; the picture conversion 2 % (widened) and 8 %. The version before
this one ran in the car and was no faster than TI's. This one [ran there too](#in-the-car), for about a minute and a half: the
conversion is faster than TI's, the decoding about the same. Until one has had a long drive,
CI should reuse prebuilt TI blobs.

"Cycles" here come from a simulator. It has the core's rules and, with `-c`, a rough model of the caches: good for
comparing two builds, not a statement about the car.

## The hand-written loops

GCC software-pipelines loops only for the C64x+ and later, never for the plain C64x of the DM642. Compiled from C, the
picture conversion took 5 to 11 times TI's cycles and weighted prediction doubled the decoder's. So those loops are assembly:

| File in `kernels/` | What |
|---|---|
| `gen_la.py` | the loop bodies: which C64x instructions, written by hand from our C, without registers, units or order |
| `sched.cpp` | our scheduler: overlaps the iterations and picks cycles, units and registers |
| `kernels.s` | its output, 28 loops, committed. `make.sh` makes it again (about half a minute) |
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
| start code scan (`k_scan`), 8 bytes | - | 2 |
| plane prediction (`k_plane`), a row of 16 bytes | - | 7 |
| CABAC contexts (`k_ctx`), 4 contexts | - | 5 |

A loop runs with interrupts off, for at most about 1,700 cycles; TI's build allows itself 2,000.

## What made it as fast as TI's

After the first car test, in the order of their effect:

- **The order of the functions** (`layout.txt`). The DSP's instruction cache is 16 KB, direct-mapped. `sim/layout.cpp` replays
  the lines fetched for six clips and searches for an order with few conflicts: about 40 % fewer estimated stalls. Make it
  again when code sizes change much; any order works.
- **Plain C instead of inline assembly** in the arithmetic decoder, and word stores for byte loops (`kernels/glue.py`). GCC lets
  every load under way finish before an inline assembly instruction.
- **`align.py`**: a branch to a packet that spans two fetch packets costs a cycle. asm6x pads loops with parallel NOPs, GNU as does
  not; this does.
- **`-fno-guess-branch-probability -fno-tree-ter -fno-tree-sink`** (found by trying): faster and smaller, so that the deblocking fits
  into L2 without `-Os`.
- **The conversion** without a division per tile, with its common case calling the kernel directly, and its code in one piece.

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
| blob | 1,085,728 bytes | 1,085,600 bytes |
| code in SDRAM | 167,520 | 191,200 |
| code in L2 | 46,944 | 45,472 (with `-Os` for `c64avc_cabac.c`, else it does not fit) |

All five images link, and pass `wordswap.py`, `blob_patch.py` and the format checks of `cpl/tools/build.py`.

Decoding, in the simulator. Both blobs are **bit-exact with FFmpeg on all ten clips**. Million cycles per frame:

| Clip | Core: TI | GCC | With estimated stalls: TI | GCC | |
|---|---|---|---|---|---|
| main 800x480, weighted prediction | 10.42 | 7.18 | 11.73 | 8.17 | -30 % |
| high 800x480, 3 references | 4.91 | 5.04 | 6.08 | 6.00 | -1.3 % |
| high 1280x720 | 23.98 | 16.94 | 27.44 | 19.64 | -28 % |
| high 800x480, 4 slices | 10.48 | 7.31 | 11.76 | 8.31 | -29 % |
| intra only 800x480 | 12.09 | 12.76 | 14.81 | 13.95 | -5.9 % |
| weighted prediction, 3 references | 8.41 | 5.32 | 9.74 | 6.32 | -35 % |
| 720x404 (cropped) | 6.64 | 4.19 | 7.71 | 5.03 | -35 % |
| 800x320, one reference (as CarPlay's), noise | 3.17 | 3.31 | 3.86 | 3.82 | -0.9 % |
| the same, test pattern | 2.13 | 2.21 | 2.60 | 2.57 | -1.0 % |
| the same, smooth zoom | 2.50 | 2.61 | 3.00 | 2.98 | -0.4 % |

The stalls are cache misses (`-c`), the cross path and branches across fetch packets. In core cycles alone GCC's build is
still 3-6 % behind without weighted prediction. The four clips `layout.txt` was not made from (1280x720, slices, weighted
prediction, cropped) gain as much as the others.

The conversion as the shim calls it (`sim/conv.cpp`), million cycles per picture with stalls: widened 800x320 1.65 (TI), 1.61;
1280x480 0.57, 0.53.

Picture conversion and library loops, cycles over TI's:

| Loop | with `kernels/` | C only |
|---|---|---|
| `yuvpack_rows` | x1.0 | x5.3 (repack) to x11.1 (BT.709) |
| `hscale` luma, chroma row | x1.1, x0.9 | chroma x7 |
| `hup_tile` | x1.0 | x7.6 |
| `memset`, `memcpy` (1,500 bytes) | x1.3, x1.2 | x6.3, x1.9 |
| the scalers' tables, once per picture size | x1.9 to x2.6 | not measured apart |

`sim/loops.cpp` compares the loops with the compiled C on 4,644 cases a run: every byte order and conversion, broken widths,
runs shorter than the overlap, weights and offsets at their limits, start codes at every place. Four runs, two of them with
interrupts every 31 and 97 cycles, show no difference. `compare_asm.py` finds the padded assembly the same as asm6x's.

With interrupts injected about every 7 and every 97 cycles, the blob still decodes four clips
correctly. Stack use on the decode path is at most 1,688 bytes (TI), 1,776 (GCC).

A fault of `sched.cpp` was found here: a kernel that used B3 itself could return through it before it was reloaded. No kernel of the
blob that ran in the car had it; `check.py` looks for it now.

## A bug in TI's output, found on the way

The first pixel of a row from `hscale_row_y` (Wide mode's scaler, `../shim/c64x/hscale.c`) is wrong in the **TI** blob.
cl6x turns the clamp `if (i < 0) i = 0` in `one_ref` into an unsigned compare, so index -1 reads the last pixel of the
row. In the test, 1280 to 720, pixel 0 was 208 where `hscale_row_ref` on the PC gives 197; GCC's blob gives 197. It is
one column at the left edge. Not fixed on this branch; commit 89e3d92 (`claude/elegant-kare-a69be6`) fixes it for the TI build.

## In the car

**The version before the last speed-up** (commit 18ad8a9), 2026-12-26, DSP image 2363004 (HmiMain B1107-501-1123S), blob fnv 0xa90c823e, about 2.5 minutes of pictures in Balanced
and Sharp, from the car's own logs. No decode errors, no DSP stall, no wrong bytes. Decode time in ms by size of the coded
picture (`avc: dk`), 800x320; windows that span a change of mode are left out. Different use, so not the same pictures:

| Blob, session | < 3 KB | 3-8 KB | 8-30 KB | >= 30 KB | Conversion with widening | Shown/s |
| --- | --- | --- | --- | --- | --- | --- |
| TI, short session of 25 Dec | 5.6 | 7.9 | 14.1 | 27.7 | 6.7 | 27.6 |
| TI, long session of 26 Dec | 6.0 | 7.2 | 14.5 | 25.3 | 6.9 | 29.8 |
| GCC | 5.9 | 7.6 | 14.7 | 29.7 | 7.5 | 26.5 |

So about the same for ordinary pictures, slower for the largest (7-17 %) and in the conversion (about 10 %). The gain with
weighted prediction in the simulator does not show. Sharp has no comparable TI session.

**The present version** (commit 6540c24, blob fnv 0xfcafe363), 2026-12-26, the same car, about 25 s in Sharp and 60 s in Balanced,
against the version before it, logged minutes earlier. No decode errors, no dropped or wrong pictures. 800x320:

| Blob | < 3 KB | 3-8 KB | 8-30 KB | >= 30 KB | Conversion with widening | Shown/s |
| --- | --- | --- | --- | --- | --- | --- |
| GCC, version before, same day | 6.0 | 7.9 | 14.9 | 29.5 | 7.5 | 26.5 |
| GCC, present | 5.5 | 7.6 | 14.7 | 28.8 | 5.7 | 27.3 |

The conversion takes 23 % less time than before, and 7-16 % less than in two TI sessions (6.2 and 6.9 ms). Decoding at equal
coded size is about 3 % faster than before (the simulator said 10 %) and about 4 % slower than TI's long session. That
rests on four windows of 300 pictures, so it is not a sure difference. Sharp: too few pictures to say; its conversion 3.9 ms, 4.1
to 4.4 before. Pictures a second depend on what the phone sends.

**Higher offered rates** (test branch `claude/fps-limits-usb3`: 25, 40 and 50 instead of 20, 30 and 30), the same blob and day, about 3.5
minutes of pictures, no decode errors. Shown per second on average, with the time from arrival to the screen:

| Mode | Offered | Shown/s, average (best 50 pictures) | Arrival to screen | From the iPhone |
| --- | --- | --- | --- | --- |
| Sharp 1280x480, 68 s | 25 | 21.4 (25) | 109 ms | 701 KB/s |
| Balanced 800x320, 49 s | 40 | 34 (42) | 96 ms, at worst 440 | 515-635 KB/s |
| Smooth 720x240, 82 s | 50 | 40 (45) | 68 ms, at worst 367 | 528 KB/s |

## Not tested

- Long playback, and any other car or DSP image.
- The cache model's costs are round guesses, the size of the L2 cache is an assumption, and SDRAM traffic of the QDMA and memory
  bank conflicts are not in it. It gave the right sign for the conversion (slower than TI's, as the car showed).
- In the simulator, the shim's own entry points, the video output (`rgbout.c`, `pcim.c`), the clock block and calls into the car's image:
  not run there (the car ran them). The simulator calls the decoder and the conversion kernels directly.
- How much of the decoder the ten synthetic x264 clips reach. No CarPlay recording was tried.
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
- After larger changes: `decode SIM CLIP -T TRACE` for a few clips, then `layout ld.map 50 TRACE... > gcc/layout.txt`.
- Clips: H.264 without B frames, e.g. `ffmpeg -f lavfi -i testsrc2=size=800x480 -frames:v 12 -c:v libx264 -bf 0
  -pix_fmt yuv420p clip.264`.
