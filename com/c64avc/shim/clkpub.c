/*
 * clkpub: the DSP clock block in the RGB mailbox page. Design and contract: clkpub.h. Our own file (bmw-cic port).
 * C89 + stdint.
 */
#include <stdint.h>
#include <string.h>

#include "clkpub.h"
#include "pcim.h"
#include "shim.h"
#include "shim_image.h"

clkpub_stats_t clkpub_stats;

#ifdef _TMS320C6X
typedef int (*dbg_printf_fn)(int level, const char *fmt, ...);
typedef void (*cache_fn)(void *addr, uint32_t bytes, int wait);
typedef uint32_t (*hwi_off_fn)(void);
typedef void (*hwi_restore_fn)(uint32_t key);
typedef void *(*tsk_create_fn)(void (*fxn)(void), void *attrs, ...);
#define LOG(args)             (((dbg_printf_fn)IMG_DBG_PRINTF) args)
#define CACHE_WBINV_L1D(a, n) (((cache_fn)IMG_CACHE_WBINV_L1D)((a), (n), 1))
#define CACHE_WB(a, n)        (((cache_fn)IMG_CACHE_WB_RANGE)((a), (n), 1))
#define CACHE_INV_L2(a, n)    (((cache_fn)IMG_CACHE_INV_L2)((a), (n), 1))
#define HWI_OFF()             (((hwi_off_fn)IMG_HWI_DISABLE)())
#define HWI_RESTORE(k)        (((hwi_restore_fn)IMG_HWI_RESTORE)(k))
#define RDW(a)                (*(volatile uint32_t *)(a))
#define ALIGNED(x)            x
#else
#define LOG(args)             (shim_host_printf args)
#define CACHE_WBINV_L1D(a, n) ((void)(a), (void)(n))
#define CACHE_WB(a, n)        (shim_host_cache_wb((a), (n), 1))
#define CACHE_INV_L2(a, n)    ((void)(a), (void)(n))
#define HWI_OFF()             0u
#define HWI_RESTORE(k)        ((void)(k))
#define RDW(a)                host_word(a)
#define NHOST 16
static struct { uint32_t addr, v; } host_words[NHOST];
static uint32_t host_word(uint32_t a)
{
    int i;
    for (i = 0; i < NHOST; i++)
        if (host_words[i].addr == a)
            return host_words[i].v;
    return 0;
}
void clkpub_host_set(uint32_t addr, uint32_t value)
{
    int i;
    for (i = 0; i < NHOST; i++)
        if (host_words[i].addr == addr || host_words[i].addr == 0) {
            host_words[i].addr = addr;
            host_words[i].v = value;
            return;
        }
}
#endif
#define L 10

/* SDRAM images, cache-line aligned so the write-backs / invalidates touch nothing else */
#ifdef _TMS320C6X
#pragma DATA_ALIGN(ctl, 128)
#pragma DATA_ALIGN(ctl2, 128)
#pragma DATA_ALIGN(blk, 128)
#pragma DATA_ALIGN(stack, 8)
static uint32_t ctl[32], ctl2[32], blk[32];
#ifdef C64_STAGE_TIMING
static uint8_t stack[4096];                 /* measuring build: the task also logs the "avc: fld" line */
#else
static uint8_t stack[2048];
#endif
#else
static uint32_t ctl[32] __attribute__((aligned(128))), ctl2[32] __attribute__((aligned(128)));
static uint32_t blk[32] __attribute__((aligned(128)));
#endif
#define BLK_ODD 16u                         /* blk[16]: the odd seq written first */

/* set by the decode task (clkpub_session), read by ours */
static volatile struct { uint32_t session, mbox, gen; int made; } C;
/* our task's own */
static struct {
    uint32_t gen, pass, seq, period, rebases, last_pts, last_tick;
    int enabled, have_last, last_normal, warned;
} K;

uint32_t clkpub_period(void) { return K.period ? K.period : CLKPUB_PERIOD_MS; }

/* htime counts -> microseconds (62.5 counts per us, inferred) */
static uint32_t ht_us(uint32_t t) { return t / 125u * 2u + (t % 125u) * 2u / 125u; }

#if defined(_TMS320C6X) && defined(C64_STAGE_TIMING)
/* Measuring build: the task wakes every tick (1 ms) instead of every period, samples tvo's current-display record
 * (pointer and its PTS, the words fill() snapshots, with interrupts off for the reads as there) into fldstat.h's
 * counters, logs them every 5 s while the picture changes, and runs clkpub_pass once per period as before. No new
 * task, no interrupt, no hook in the stock firmware: only more wake-ups of this one (priority 14). */
#include "fldstat.h"
typedef uint32_t (*htime_fn)(void);
#define HTIME() (((htime_fn)IMG_HTIME)())
static fldstat_t FS;

static void fld_sample(uint32_t dt_us)
{
    uint32_t key, cur, pts;
    key = HWI_OFF();
    cur = RDW(IMG_TVO_CUR_DISPLAY);
    pts = cur >= 0x80000000u && cur < 0x82000000u ? RDW(cur + 0x40u) : 0xffffffffu;
    HWI_RESTORE(key);
    fld_poll(&FS, dt_us, cur, pts);
    if (!fld_window_done(&FS))
        return;
    /* n changes, t window ms, p polls, g longest poll gap 0.1 ms, u intervals not binned; bins (ms):
     * <=14 15-18 19-22 23-30 31-36 37-45 >45. Under 75 characters. */
    if (FS.n)
        LOG((L, "avc: fld n%d t%d p%d g%d u%d b %d %d %d %d %d %d %d", FS.n, FS.since_win / 1000u, FS.polls,
             FS.gap_max / 100u, FS.u, FS.b[0], FS.b[1], FS.b[2], FS.b[3], FS.b[4], FS.b[5], FS.b[6]));
    fld_window_reset(&FS);
}

static void clk_task(void)
{
    uint32_t last, now, d, dt, since = 0, wakes = 0;
    fld_init(&FS);
    last = HTIME();
    for (;;) {
        pcim_sleep(1u);
        now = HTIME();
        /* htime is read without a lock and can step back by up to one tick (as in pcim.c's ht_since): count 0 then
         * and keep last, so the next interval is measured from the later reading and nothing is counted twice */
        d = now - last;
        if (d >= 0x80000000u)
            dt = 0;
        else {
            dt = ht_us(d);
            last = now;
        }
        fld_sample(dt);
        since += dt;
        /* also by wake-ups, so the clock block is published even if htime stops advancing */
        if (since >= clkpub_period() * 1000u || ++wakes >= clkpub_period()) {
            since = 0;
            wakes = 0;
            clkpub_pass();
        }
    }
}
#else
static void clk_task(void)
{
    for (;;) {
        pcim_sleep(clkpub_period());
        clkpub_pass();
    }
}
#endif

void clkpub_session(uint32_t session, uint32_t mbox)
{
    C.session = session;
    C.mbox = mbox;
    C.gen++;
    if (C.made)
        return;
    C.made = 1;
    if (pcim_init() != PCIM_OK) {
        clkpub_stats.task = (uint32_t)-1;
        LOG((L, "clk: PCI master lock FAILED: no clock block"));
        return;
    }
#ifdef _TMS320C6X
    {
        uint32_t attrs[7];
        void *t;
        memcpy(attrs, (const void *)IMG_TSK_ATTRS_DEFAULT, sizeof(attrs));
        attrs[0] = (uint32_t)CLKPUB_TSK_PRI;
        attrs[1] = (uint32_t)(uintptr_t)stack;
        attrs[2] = sizeof(stack);
        attrs[5] = (uint32_t)(uintptr_t)"clkpub";
        t = ((tsk_create_fn)IMG_TSK_CREATE)(clk_task, attrs, 0);
        clkpub_stats.task = t ? 1u : (uint32_t)-1;
        LOG((L, "clk: task %s (priority %d, default priority %d)", t ? "made" : "FAILED: no clock block",
             CLKPUB_TSK_PRI, ((const int32_t *)IMG_TSK_ATTRS_DEFAULT)[0]));
    }
#else
    (void)clk_task;
    clkpub_stats.task = 1;
#endif
}

/* the host's clock control, twice until two reads agree (the host writes enable 0, fields, enable 1) */
static int read_ctl(uint32_t mbox)
{
    uint32_t i;
    int e;
    for (i = 0; i < 4u; i++) {
        uint32_t *dst = i & 1u ? ctl2 : ctl;
        CACHE_INV_L2(dst, 128u);
        e = pcim_xfer(0, dst, mbox + CLKPUB_CTL, CLK_C_WORDS * 4u);
        CACHE_INV_L2(dst, 128u);
        CACHE_WBINV_L1D(dst, 128u);
        if (e)
            return e;
        if (i && memcmp(ctl, ctl2, CLK_C_WORDS * 4u) == 0)
            break;
    }
    if (i & 1u || i == 4u)
        memcpy(ctl, ctl2, CLK_C_WORDS * 4u);
    return 0;
}

/* pcim_sync_list's fill: the lock is held; the snapshot with interrupts off, then the image written back */
static void fill(void *ctx, uint32_t wait)
{
    uint32_t key, tick, pts, btick, mode, speed, cur, ref;
    int normal;
    (void)ctx;
    key = HWI_OFF();
    tick = RDW(IMG_DSP_MS_TICK);
    pts = RDW(IMG_AVS_BASE_PTS);
    btick = RDW(IMG_AVS_BASE_TICK);
    mode = RDW(IMG_AVS_MODE);
    speed = RDW(IMG_AVS_SPEED);
    blk[CLK_K_APTS] = RDW(IMG_AVS_LAST_APTS);
    blk[CLK_K_AERR] = RDW(IMG_AVS_AUD_ERR);
    blk[CLK_K_AES] = RDW(IMG_AES_FILL_PCT);
    cur = RDW(IMG_TVO_CUR_DISPLAY);
    blk[CLK_K_DISP] = cur >= 0x80000000u && cur < 0x82000000u ? RDW(cur + 0x40u) : 0xffffffffu;
    blk[CLK_K_READY] = RDW(IMG_TVO_READY_COUNT);
    HWI_RESTORE(key);
    /* avSync_clock_now 0x81f12a74 on the same words */
    normal = (mode & 0x1080u) == 0 && speed == 100u;
    ref = pts == 0xffffffffu ? 0xffffffffu : normal ? pts + 45u * (tick - btick) : pts;
    /* a rebase: base moved while the clock runs (frozen, avSync keeps base_tick = tick: not counted) */
    if (K.have_last && normal && K.last_normal && pts != 0xffffffffu && (pts != K.last_pts || btick != K.last_tick)) {
        K.rebases++;
        clkpub_stats.rebases++;
    }
    K.have_last = 1;
    K.last_normal = normal;
    K.last_pts = pts;
    K.last_tick = btick;
    K.seq += 2u;
    blk[CLK_K_MAGIC] = CLKPUB_BLK_MAGIC;
    blk[CLK_K_SEQ] = K.seq;
    blk[CLK_K_TICK] = tick;
    blk[CLK_K_BASE_PTS] = pts;
    blk[CLK_K_BASE_TICK] = btick;
    blk[CLK_K_REF] = ref;
    blk[CLK_K_MODE] = mode;
    blk[CLK_K_SPEED] = speed;
    blk[CLK_K_REBASES] = K.rebases;
    blk[CLK_K_SESSION] = C.session;
    blk[CLK_K_LOCKWAIT] = ht_us(wait);
    blk[BLK_ODD] = K.seq - 1u;
    if (wait > clkpub_stats.wait_max)
        clkpub_stats.wait_max = wait;
    CACHE_WBINV_L1D(blk, sizeof(blk));
    CACHE_WB(blk, sizeof(blk));
}

void clkpub_pass(void)
{
    uint32_t gen = C.gen, mbox = C.mbox, session = C.session;
    pcim_seg_t sg[3];
    int e;
    clkpub_stats.passes++;
    if (!mbox || !pcim_hooks_seen())
        return;
    if (gen != K.gen) {             /* a new session / address: seq from 0, the control read now */
        K.gen = gen;
        K.pass = 0;
        K.seq = 0;
        K.enabled = 0;
        K.rebases = 0;
        K.have_last = 0;
        K.warned = 0;
    }
    if (K.pass++ % CLKPUB_CTL_EVERY == 0) {
        int was = K.enabled;
        clkpub_stats.ctl_reads++;
        e = read_ctl(mbox);
        K.enabled = !e && ctl[CLK_C_MAGIC] == CLKPUB_CTL_MAGIC && ctl[CLK_C_VERSION] == CLKPUB_VERSION &&
                    ctl[CLK_C_SESSION] == session && ctl[CLK_C_ENABLE] == 1u;
        K.period = ctl[CLK_C_PERIOD] >= 10u && ctl[CLK_C_PERIOD] <= 100u ? ctl[CLK_C_PERIOD] : CLKPUB_PERIOD_MS;
        if (!K.enabled && !e && ctl[CLK_C_MAGIC] == CLKPUB_CTL_MAGIC && ctl[CLK_C_ENABLE] == 1u)
            clkpub_stats.ctl_bad++;
        if (K.enabled != was || (e && K.warned++ < 4))
            LOG((L, "clk: block %s (control magic %x version %d session %x enable %d period %d, pcim %d)",
                 K.enabled ? "on" : "off", ctl[CLK_C_MAGIC], ctl[CLK_C_VERSION], ctl[CLK_C_SESSION],
                 ctl[CLK_C_ENABLE], K.period, e));
    }
    if (!K.enabled)
        return;
    sg[0].dsp = blk + BLK_ODD;
    sg[0].bus = mbox + CLKPUB_BLK + 4u * CLK_K_SEQ;
    sg[0].n = 4u;
    sg[1].dsp = blk + CLK_K_TICK;
    sg[1].bus = mbox + CLKPUB_BLK + 4u * CLK_K_TICK;
    sg[1].n = (CLK_K_WORDS - CLK_K_TICK) * 4u;
    sg[2].dsp = blk;
    sg[2].bus = mbox + CLKPUB_BLK;
    sg[2].n = 8u;
    e = pcim_sync_list(sg, 3, fill, 0);
    if (e) {
        clkpub_stats.errors++;
        if (clkpub_stats.errors <= 4u || clkpub_stats.errors % 1024u == 0)
            LOG((L, "clk: publish failed (pcim %d), errors %d", e, clkpub_stats.errors));
        return;
    }
    clkpub_stats.publishes++;
}
