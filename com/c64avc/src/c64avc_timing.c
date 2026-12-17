/*
 * c64avc_timing.c: the stage timing of c64avc_timing.h. Compiled in the measuring build only (STAGET=1).
 */
#include "c64avc_internal.h"
#include "c64avc_timing.h"

c64avc_tm_t c64avc_tm;

/* called by the MB loop (src/c64x/c64avc_dec_c64x.asm) in place of c64avc_reconstruct_mb_batch */
void c64avc_tm_recon(c64avc_dec_t *dec, uint32_t mb_x0, uint32_t mb_y, uint32_t n, int has_pref0,
                     const c64avc_mc_job_t *job0)
{
    uint32_t t0 = C64_TM_NOW();
    c64avc_reconstruct_mb_batch(dec, mb_x0, mb_y, n, has_pref0, job0);
    c64avc_tm.recon += C64_TM_NOW() - t0;
}

void c64avc_tm_mc_wait(void *scr)
{
    uint32_t t0 = C64_TM_NOW();
    c64avc_qdma_wait((c64avc_l2scr_t *)scr);
    c64avc_tm.mcw += C64_TM_NOW() - t0;
    c64avc_tm.n_mcw++;
}

void c64avc_tm_out_wait(void *scr)
{
    uint32_t t0 = C64_TM_NOW();
    c64avc_qdma_wait((c64avc_l2scr_t *)scr);
    c64avc_tm.outw += C64_TM_NOW() - t0;
    c64avc_tm.n_outw++;
}
