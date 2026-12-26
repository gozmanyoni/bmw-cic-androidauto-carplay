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
| `scripts/` | the facts dspload's image patch needs (`blob_patch.py`), the blob's big-endian copy (`wordswap.py`), for checks |

## Building the blob

`tools/build.sh dsp` in the repository's root builds it for all five DSP images with GCC, in Docker, into `build/dsp` (or `DSP_BUILD`).
No TI tools are needed. The hand-written assembly keeps TI's syntax and the C its pragmas; `gcc/ti2gas.py` and `gcc/ti2gcc.py`
translate copies of them.

- The images: 2356132 (output `dsp-c64avc/`), 2363004, 2362340 (CIC 1023C's DSP 4.01), 2362232 (CIC 1023B's DSP 3.92) and 2026684 (CIC
  0947B's DSP of Sep 4 2009), output `dsp-<image>-c64avc/`. Each gives `blob.bin` (what the stick carries) and `blob.map`.
- To check a blob against a stock `dvd_dm642.bin` at hand: `scripts/wordswap.py DIR/blob.bin DIR/blob_be.bin`, then
  `scripts/blob_patch.py --image IMAGE DIR dvd_dm642.bin`.
