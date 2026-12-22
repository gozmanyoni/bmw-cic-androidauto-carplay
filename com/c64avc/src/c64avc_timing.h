/*
 * c64avc_timing.h: where a picture's decode time goes, per stage. Measuring build only (C64_STAGE_TIMING:
 * STAGET=1 for scripts/dsp_build.sh); without it every macro is empty and the code is the normal build's.
 *
 * Times are the image's htime counts (62.5 per us, CPU / 8). They are wall time: whatever preempts the decode task
 * (audio, the PCI interrupts) counts in the stage it interrupts. The shim takes and clears the sums at every picture.
 *   loop   the MB loop of c64avc_dec_decode_slice_data: CABAC parsing, neighbour state, prefetches, and recon
 *   recon  of loop: c64avc_reconstruct_mb_batch (MC, intra prediction, transforms)
 *   mcw    of recon: waiting for reference blocks (n_mcw waits, each with its marker transfer and two htime calls)
 *   dbk    end of a row: saving its last lines for intra prediction, and deblocking
 *   out    end of a row: writing it and its padding into the DPB (n_outw waits, outw of it)
 * Not counted: the row callback (conversion for the screen) and the yield to audio.
 * Also: nref, num_ref_idx_l0_active of the picture's last P slice (0: none), and the P macroblocks (not skipped)
 * that c64x/c64avc_cabac_p.asm hands to c64avc_parse_mb_rest(): fb_ref an inter type other than P_8x8 (only when
 * num_ref_idx_l0_active != 1), fb_8x8 P_8x8, fb_intra an intra type.
 */
#ifndef C64AVC_TIMING_H
#define C64AVC_TIMING_H

#if defined(C64_STAGE_TIMING) && defined(_TMS320C6X)
#include <stdint.h>
#include "shim_image.h"

#define C64_TM_NOW() (((uint32_t (*)(void))IMG_HTIME)())

typedef struct c64avc_tm {
    uint32_t t;                 /* the last lap's end */
    uint32_t loop, recon, mcw, dbk, out, outw, n_mcw, n_outw;
    uint32_t nref, fb_ref, fb_8x8, fb_intra;
} c64avc_tm_t;
extern c64avc_tm_t c64avc_tm;

/* the stage that ends here; C64_TM_START: what went before belongs to none */
#define C64_TM_START()    do { c64avc_tm.t = C64_TM_NOW(); } while (0)
#define C64_TM_LAP(stage) do { uint32_t n_ = C64_TM_NOW(); c64avc_tm.stage += n_ - c64avc_tm.t; c64avc_tm.t = n_; } while (0)
#define C64_TM_SET(f, v)  ((void)(c64avc_tm.f = (uint32_t)(v)))
#define C64_TM_COUNT(f)   ((void)(c64avc_tm.f++))
/* (in SDRAM: the hot L2 code has no room) */
void c64avc_tm_mc_wait(void *scr);
void c64avc_tm_out_wait(void *scr);
#else
#define C64_TM_START()    ((void)0)
#define C64_TM_LAP(stage) ((void)0)
#define C64_TM_SET(f, v)  ((void)0)
#define C64_TM_COUNT(f)   ((void)0)
#endif

#endif
