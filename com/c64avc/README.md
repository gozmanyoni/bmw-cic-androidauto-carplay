# com/c64avc: the H.264 decoder blob for the CIC's DM642 DSP

c64avc is an H.264 High-profile decoder (CABAC, no B slices) for the TI DM642's plain C64x core: the
per-macroblock stages are hand-scheduled C64x assembly, the rest C89. The shim wraps it in BMW's vdd -> CAL
XDAIS/IVIDDEC decoder table, writes the pictures to the head unit's video output over PCI, and is linked with the
decoder into a position-fixed blob that dspload (cpl/src/dsp/dspload) puts into the car's DSP image.

| Path | What |
|---|---|
| `src/` | the decoder: C (the reference, cold paths, and the PC build) |
| `src/c64x/` | the decoder's hand-written C64x assembly (`.asm`), used on the DSP |
| `shim/` | the XDAIS/IVIDDEC + IDMA2 shim (`shim.c`), the video output (`rgbout.c`, `pcim.c`), the DSP clock block (`clkpub.c`), the decoder interface (`avcd.h`, `avcd_c64avc.c`), the car images' addresses (`shim_image*.h`) |
| `shim/c64x/` | 4:2:0 -> 4:2:2 packing (`yuvpack`), the Wide-mode horizontal scaler (`hscale`), the few libc functions the blob needs, the C64x intrinsics modelled in C for the PC (`c6x_host.h`) |
| `shim/blob/` | the blob's header and init |
| `gcc/` | the blob's build with GCC (`build.sh`), the hand-written loops it needs, a simulator: see [gcc/README.md](gcc/README.md) |

## Building the blob

`tools/build.sh dsp` in the repository's root builds it with GCC, in Docker, into `build/dsp` (or `DSP_BUILD`): one blob for every DSP
image. No TI tools are needed. The hand-written assembly keeps TI's syntax and the C its pragmas; `gcc/ti2gas.py` and `gcc/ti2gcc.py`
translate copies of them. More in [gcc/README.md](gcc/README.md).

`h264blob_any.bin` is the decoder and the list of the 508 places in it that hold an address of BMW's image. `dspload fit`
puts in the car's own when it installs:

- **known image** (`shim/shim_image_<size>.h`, five of them): from the list `gcc/anyblob.py header` makes for dspload. After a change to
  those files or to the names in `shim_image_any.h`, run `python3 com/c64avc/gcc/anyblob.py header cpl/src/dsp/dspload/img_syms.h`.
- **unknown image**: found in it by patterns (`cpl/src/dsp/dspload/img_find.h`), made by `gcc/find_gen.py` from the stock 2363004
  image. Each address needs two signs that agree and none against, and the image's tables, calls and use of memory must
  fit; otherwise it is refused.

`python3 cpl/tools/test_dspload.py h264blob_any.bin dvd_dm642.bin` tests both. The patterns were only ever run on the real 2363004
image and on copies of it with code and data moved: no other stock image was at hand.
