/*
 * The 2356132-byte DSP image (C13 / B1009-500-1019C), and what each name is, for the other images' files too.
 * Read by gcc/anyblob.py, which gives the values to dspload; no source includes it.
 */
/* vdd -> CAL table cal_viddec_fxns: filled from .cinit record 0x8197a6a8 (file 0x134ea4, size 0x34,
 * data from file 0x134eac). The image patch writes our 12 function words over file 0x134eb0..0x134edc;
 * word 0 (+0x00) stays: vdd and cal_algAlloc store the CAL stream type there at run time. */
#define SHIM_CAL_TABLE_ADDR   0x81983400u
#define SHIM_CAL_CINIT_FILE_OFS   0x134eb0u   /* first of the 12 function words */

/* The original 13 words of that table (word 0 is 0 in .cinit). */
#define ORIG_CAL_IMPLID       0x00000000u
#define ORIG_CAL_ACTIVATE     0x8197be04u
#define ORIG_CAL_ALLOC        0x8197be40u
#define ORIG_CAL_ALGCONTROL   0x8197bdfcu
#define ORIG_CAL_DEACTIVATE   0x8197c1f0u
#define ORIG_CAL_FREE         0x8197c384u
#define ORIG_CAL_INIT         0x8197cce4u
#define ORIG_CAL_MOVED        0x8197bcdcu
#define ORIG_CAL_NUMALLOC     0x8197bcd4u
#define ORIG_CAL_PROCESS      0x8197cfe0u
#define ORIG_CAL_CONTROL      0x8197d6d4u
#define ORIG_CAL_EXT2C        0x8197da3cu
#define ORIG_CAL_EXT30        0x8197da74u

/* IDMA2_Fxns cal_idma2_fxns at 0x81983434: .cinit record 0x8197a6e8 (file 0x134ee4 {0x14, 0x81983434},
 * data from file 0x134eec); its 4 function words are at file 0x134ef0..0x134efc. */
#define SHIM_IDMA2_TABLE_ADDR 0x81983434u
#define SHIM_IDMA2_CINIT_FILE_OFS 0x134ef0u
#define ORIG_IDMA2_IMPLID     0x00000000u
#define ORIG_IDMA2_CHANGE     0x8197bc34u
#define ORIG_IDMA2_GETCNT     0x8197dac0u
#define ORIG_IDMA2_GETCHANS   0x8197db04u
#define ORIG_IDMA2_INIT       0x8197db3cu

/* Image functions the shim calls (all > 4 MiB away from the blob: through pointers). */
/* int dbg_printf(int level, const char *fmt, ...): prints if level <= the SetDbgLvl value (cicaalive: 10);
 * task context only (it takes a lock). */
#define IMG_DBG_PRINTF        0x81f96b80u
/* void cache_wb_range(void *addr, unsigned bytes, int wait): L2WBAR/L2WWC. */
#define IMG_CACHE_WB_RANGE    0x81fa63a0u
/* void cache_wbinv_l1d_range(void *addr, unsigned bytes, int wait): L1DWIBAR/L1DWIWC (0x01844030/34), and
 * void cache_inv_l1p_range(void *addr, unsigned bytes, int wait): L1PIBAR/L1PIWC (0x01844020/24). Same
 * sequence as cache_wb_range with the other register pair: lock, BAR = addr, WC = (bytes + 3) >> 2, wait on WC. */
#define IMG_CACHE_WBINV_L1D   0x81fa6ea0u
#define IMG_CACHE_INV_L1P     0x81fa6fa0u
/* unsigned htime(void): BIOS tick count x 62500 + TIMER0.CNT (0x01940008). Leaf function returning in A4.
 * 62500 counts per 1 ms BIOS tick (62.5 counts per microsecond). */
#define IMG_HTIME             0x81999ec0u

/* PCI master sharing (pcim.c). */
/* int pci_master_read(unsigned count, unsigned pci_src -> PCIMA, void *dsp_dst -> DSPMA), START = 2;
 * int pci_master_write(unsigned count, const void *dsp_src -> DSPMA, unsigned pci_dst -> PCIMA), START = 1.
 * Both flush whatever is in flight and return at once (no lock, no wait). */
#define IMG_PCI_MASTER_READ   0x81f8bc38u
#define IMG_PCI_MASTER_WRITE  0x81f8bb48u
/* Their only callers, in pciipc_stream_dma_step (unconditional B disp, p-bit 0): file offsets in the 2356132
 * image (section 26: load 0x81ec0000, data at file 0x3fd34), stock branch words, and fetch packets. dspload
 * re-points them to the blob header v2 words +0x24 / +0x28. */
#define IMG_IPC_READ_CALL     0x81eed4d4u   /* word 0x013cef10, file 0x6d208, fetch packet 0x81eed4c0 */
#define IMG_IPC_WRITE_CALL    0x81eed594u   /* word 0x013cb910, file 0x6d2c8, fetch packet 0x81eed580 */
/* pci_event_handlers {fxn, arg} x 2: [1] = PCIE_MASTERTRANSFERCOMPLETE, set by pciipc_pci_init to
 * pciipc_on_master_done 0x81eec8f0; pci_isr calls fxn(0, arg) in HWI context. */
#define IMG_PCI_EVT1_FXN      0x8191e1b0u
#define IMG_PCI_EVT1_ARG      0x8191e1b4u
/* DSP/BIOS (names from the call patterns; SEM_create(count A4, attrs B4 = NULL) at 0x81ef28b8 / 0x81ef2914
 * makes pciipc's sendLock (1) and ackSignal (0); SEM_pend(sem A4, timeout B4, -1 = forever) at 0x81ef0b08;
 * SEM_post through thread_signal 0x81eea460). Timeouts in BIOS ticks (1 ms, inferred). */
#define IMG_SEM_CREATE        0x8199d1a0u
#define IMG_SEM_PEND          0x8199d140u
#define IMG_SEM_POST          0x8199c4a0u

/* unsigned HWI_disable(void): returns CSR, clears GIE; void HWI_restore(unsigned key): sets GIE if key & 1. */
#define IMG_HWI_DISABLE       0x8199d320u
#define IMG_HWI_RESTORE       0x8199d34cu
/* void cache_inv_l2_range(void *addr, unsigned bytes, int wait): L2IBAR/L2IWC (0x01844018/1c), same sequence
 * as cache_wb_range with the other register pair; the IPC calls it (wrapper 0x81eea4e0) before reading data
 * brought in by a master transfer. */
#define IMG_CACHE_INV_L2      0x81fa62a0u
/* TSK_Handle TSK_create(Fxn fxn, TSK_Attrs *attrs, ...): thread_create 0x81f973a0 calls it (trampoline
 * 0x81fab7e0) with A4 = fxn and a copy of the 7 default attribute words at 0x819dc5f4, then sets attrs[0]
 * priority, attrs[2] stack size 0x1000, attrs[4] environ, attrs[5] name: TSK_Attrs {priority, stack, stacksize,
 * stackseg, environ, name, exitflag}. */
#define IMG_TSK_CREATE        0x81998d80u
#define IMG_TSK_ATTRS_DEFAULT 0x819dc5f4u
/* The DSP clock: avSync_clock_now 0x81f12a74 computes ref from these words. */
#define IMG_AVS_BASE_PTS      0x81908750u   /* avsync_clk_base_pts, 45 kHz, -1 = clock stopped */
#define IMG_AVS_BASE_TICK     0x81908754u   /* avsync_clk_base_tick */
#define IMG_DSP_MS_TICK       0x819dc5d8u   /* dsp_ms_tick, 1 ms */
#define IMG_AVS_MODE          0x81908794u   /* mode bits: & 0x1080 frozen */
#define IMG_AVS_SPEED         0x819086e4u   /* play speed, 100 normal */
#define IMG_AVS_LAST_APTS     0x8190d808u   /* avsync_last_apts: output audio PTS */
#define IMG_AVS_AUD_ERR       0x8190d838u
#define IMG_AES_FILL_PCT      0x8191d12cu   /* audio ES ring fill, % */
#define IMG_TVO_CUR_DISPLAY   0x8191b600u   /* tvo_cur_display_frame: record pointer, PTS at +0x40 (inferred) */
#define IMG_TVO_READY_COUNT   0x8191bb2cu

/* End of the main code section 0x81ec0000.. (pcim.c: BMW's MASTEROK handler lies in it) */
#define IMG_MAIN_CODE_END     0x81fab8c0u
#define VDD_POOL_SEM_PTR      0x8191c848u     /* vdd's Scratch-pool semaphore handle */
