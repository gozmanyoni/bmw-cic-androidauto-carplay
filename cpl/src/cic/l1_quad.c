/* The stretch by Carmine's 2D engine: l1_quad.h says what for.
 *
 * What the calls do in this car's libraries (devg-carmine.so carmine_ctx_scaled_blit 0xc920 and its textured quad
 * 0xbe40, libgf.so.1), as far as this file relies on it:
 *  - Hardware only if: source ARGB8888 with a row length in pixels that is a power of two, destination ARGB8888, both
 *    2D accessible, no rop, chroma key or pattern in the context. Else a software loop (half a second a picture).
 *  - Source x2 / y2 are exclusive, the destination's inclusive. Rows are clamped at the texture's edges (0 and 511), not
 *    at the picture's: the last source row named is h - 1, exclusive, so nothing below the picture is ever read.
 *  - gf_context_set_filter sets the filter for reducing only (texture state bit 4). The one for enlarging is bit 8, which
 *    the driver never sets: without help each source line is only repeated. The state word is in the driver's command
 *    list, still unsent between the call and gf_draw_flush, both under libgf's lock: list_patch() sets the bit there.
 *  - Without blending the driver leaves the texture unit's combine function as the last user had it. If that was
 *    "modulate", the fourth byte (Y1) comes out wrong. list_patch() puts the driver's own command for "replace" (which is
 *    also the reset value) before the quad.
 *  - The list is only touched when it holds exactly what 0xbe40 writes; that is also the proof of the hardware path.
 * The end of a drawing is seen in memory: a small rectangle in a colour that counts up is drawn after it. */
#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifdef __QNXNTO__
#include <sys/mman.h>
#include <sys/types.h>
#endif

#include "cp_log.h"
#include "l1_layer.h"
#include "l1_quad.h"
#include "net/cp_cycles.h"
#include "rgb_mailbox.h"

#undef TAG
#define TAG "l1"

#define Q_ARGB8888 0x1420u           /* GF format; checked by what gf_surface_get_info gives for the rows */
#define Q_SRC_W 1024
#define Q_SRC_H 512
#define Q_TEX_W 640                  /* 1280 pixels of YCbCr 4:2:2 */
#define Q_MARK_W 64
#define Q_MARK_H 16
#define Q_FILE "/dev/shmem/cpl.quad"

#define Q_TEST_PRIO 8                /* below HmiMain's executor (9) */
#define Q_LIVE_PRIO 12               /* the flip thread's, which waits for it */
#define Q_TEST_H 272
#define Q_REPEATS 20
#define Q_MIN_MS 10.0                /* the budget: the fastest and the median of the repeats */
#define Q_MEDIAN_MS 14.0
#define Q_SW_MS 100.0                /* a call that long was drawn by the CPU */
#define Q_WAIT_MS 120                /* one picture, from the order to the end */
#define Q_AVG_MS 20.0                /* over Q_AVG_N pictures */
#define Q_AVG_N 50
#define Q_BAD_MAX 3                  /* pictures not done, or wrong ones, in Q_BAD_MS */
#define Q_BAD_MS 60000
#define Q_STATS_MS 5000

struct l1q_api g_l1qapi;

struct q_surf {
    gf_handle h;
    lp_surface_info info;
    uint32_t bus, da;
    volatile uint32_t *px;
};

/* How a quad is drawn. */
#define V_PATCH 1u                   /* combine function set to replace */
#define V_LINEAR 2u                  /* interpolate when enlarging */
#define V_SHIFT 4u                   /* half a texel on */

enum { J_IDLE, J_ORDER, J_SENT, J_FAILED };

static struct {
    pthread_mutex_t lock;
    pthread_cond_t cond;
    int up, dead;                    /* the worker runs; objects cannot be had in this process */
    volatile int test_want, testing, ready, off;
    int live_want, live_is;
    /* made once */
    int objs;
    gf_handle dev, ctx;
    struct q_surf src[L1Q_NSRC], dst[L1Q_NDST], mark;
    unsigned var;                    /* V_* the test chose */
    int cand, linear;                /* how its pixels lie (k_cand), for the checks */
    uint32_t n;                      /* the marker's count */
    /* the order: written by the flip thread, taken by the worker (lock) */
    volatile int job;
    int jsrc, jdst;
    unsigned jh;
    volatile uint32_t jn;
    uint64_t j_begin, j_locked, j_sent;
    int j_rc;
    /* flip thread */
    int front;                       /* destination L1 was last given, -1 none */
    unsigned pics;
    unsigned bad;
    long long bad_ms;
    double avg_sum;
    unsigned avg_n;
    struct {
        long long t0;
        unsigned n, shown, late, lat_n;
        double eng, eng_min, eng_max, lockw, lock_max, lat, lat_max;
    } st;
} Q = {.lock = PTHREAD_MUTEX_INITIALIZER, .cond = PTHREAD_COND_INITIALIZER};

#ifndef __QNXNTO__
int (*l1q_test_list)(gf_handle ctx, struct l1q_list *l);
volatile uint32_t *(*l1q_test_map)(uint64_t paddr, uint32_t len);
const char *l1q_test_file = Q_FILE;
#define Q_FILE_NAME l1q_test_file
int l1q_test_busy(void) { return Q.testing || Q.test_want; }
#else
#define Q_FILE_NAME Q_FILE
struct l1q_list { uint32_t *base; int *count, *room; };
#endif

static long long q_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000LL + t.tv_nsec / 1000000L;
}

static void q_sleep(void)
{
    struct timespec t = {0, 1000000L};
    nanosleep(&t, NULL);
}

static double q_dms(uint64_t a, uint64_t b) { return (double)(int64_t)(b - a) / 1e6; }

/* ---------------- the crash guard ----------------
 * A file in RAM, gone at a reboot: 'T' while the self-test runs, 'L' while the picture goes this way, 'I' neither, then
 * how often a process ended in 'L'. */
static void guard_write(char c, int died)
{
    FILE *f = fopen(Q_FILE_NAME, "w");
    if (!f)
        return;
    fprintf(f, "%c%d\n", c, died);
    fclose(f);
}

static int guard_read(char *c)
{
    int died = 0;
    FILE *f = fopen(Q_FILE_NAME, "r");
    *c = 'I';
    if (!f)
        return 0;
    if (fscanf(f, "%c%d", c, &died) != 2)
        died = 0;
    fclose(f);
    return died;
}

static int g_died;

/* Once per process, before the first test: 0 go on. */
static int guard_check(void)
{
    char c;
    g_died = guard_read(&c);
    if (c == 'T' || g_died >= 100) {
        guard_write('T', g_died);
        LOGW(TAG, "quad: RESULT: OFF: HmiMain ended during an earlier self-test: not tried again until the CIC restarts");
        return -1;
    }
    if (c == 'L')
        g_died++;
    if (g_died >= 2) {
        guard_write('I', g_died);
        LOGW(TAG, "quad: RESULT: OFF: HmiMain ended %d times with the stretched picture on: not used again until the CIC "
                  "restarts", g_died);
        return -1;
    }
    return 0;
}

/* ---------------- libgf ---------------- */
static int q_load(void)
{
    void *gf;
    int missing = 0;
    if (g_l1qapi.blitscaled)
        return 0;
    gf = dlopen("/usr/lib/libgf.so.1", RTLD_NOW);
    if (!gf)
        return -1;
#define SYM(dst, name)                                                                                                 \
    do {                                                                                                               \
        g_l1qapi.dst = (__typeof__(g_l1qapi.dst))dlsym(gf, name);                                                      \
        if (!g_l1qapi.dst) {                                                                                           \
            LOGW(TAG, "quad: %s not found", name);                                                                     \
            missing++;                                                                                                 \
        }                                                                                                              \
    } while (0)
    SYM(dev_attach, "gf_dev_attach");
    SYM(zone, "gf_dev_select_zone");
    SYM(info, "gf_surface_get_info");
    SYM(free, "gf_surface_free");
    SYM(create, "gf_surface_create");
    SYM(ctx_create, "gf_context_create");
    SYM(ctx_surface, "gf_context_set_surface");
    SYM(ctx_filter, "gf_context_set_filter");
    SYM(ctx_fgcolor, "gf_context_set_fgcolor");
    SYM(begin, "gf_draw_begin");
    SYM(rect, "gf_draw_rect");
    SYM(flush, "gf_draw_flush");
    SYM(end, "gf_draw_end");
    SYM(blitscaled, "gf_draw_blitscaled");
#undef SYM
    if (missing)
        g_l1qapi.blitscaled = NULL;
    return missing ? -1 : 0;
}

static int surf_make(struct q_surf *s, int w, int h, unsigned stride, const char *name)
{
    static const int zones[3] = {2, 1, 0};
    struct cpr_bar b;
    uint64_t pa;
    uint32_t len = stride * (unsigned)h;
    int z, rc = -1;
    for (z = 0; z < 3 && rc != 0; z++) {
        if (g_l1qapi.zone(Q.dev, zones[z]) != 0)
            continue;
        s->h = NULL;
        rc = g_l1qapi.create(&s->h, Q.dev, w, h, Q_ARGB8888, NULL, 1u | 0x10u /* 2D, contiguous */);
        if (rc == 0 && !s->h)
            rc = -1;
    }
    g_l1qapi.zone(Q.dev, 0);
    if (rc != 0) {
        s->h = NULL;
        LOGW(TAG, "quad: %s surface %dx%d: gf_surface_create rc %d", name, w, h, rc);
        return -1;
    }
    memset(&s->info, 0, sizeof s->info);
    g_l1qapi.info(s->h, &s->info);
    pa = (uint64_t)s->info.paddr_hi << 32 | s->info.paddr_lo;
    cpr_bar2(&b);
    LOGI(TAG, "quad: %s surface: sid %u %ux%u format 0x%x stride %u flags 0x%x paddr 0x%llx (zone %d)", name, s->info.sid,
         s->info.w, s->info.h, s->info.format, s->info.stride, s->info.flags, (unsigned long long)pa, zones[z - 1]);
    if (s->info.w != (unsigned)w || s->info.h != (unsigned)h || s->info.stride != stride || !pa || !b.valid ||
        pa < b.cpu || pa - b.cpu + len > b.size || pa - b.cpu + len > 0x100000000ull || ((pa - b.cpu) & 63u) ||
        cpr_vram_bus(pa, len, &s->bus) != 0) {
        LOGW(TAG, "quad: %s surface is not as needed (stride %u, in BAR2, 64-byte aligned)", name, stride);
        return -1;
    }
    s->da = (uint32_t)(pa - b.cpu);
#ifdef __QNXNTO__
    {
        void *p = mmap_device_memory(NULL, len, PROT_READ | PROT_WRITE | PROT_NOCACHE, 0, pa);
        if (p == MAP_FAILED) {
            LOGW(TAG, "quad: %s surface: mmap_device_memory errno %d", name, errno);
            return -1;
        }
        s->px = p;
    }
#else
    s->px = l1q_test_map(pa, len);
#endif
    return s->px ? 0 : -1;
}

/* Worker, once per process. They stay: a flip, the DSP or the engine may be using any of them when a route ends. */
static int objs_get(void)
{
    unsigned char info[256];
    int i, rc;
    if (Q.objs)
        return 0;
    if (Q.dead)
        return -1;
    Q.dead = 1;                          /* cleared at the end */
    if (q_load() != 0) {
        LOGW(TAG, "quad: RESULT: OFF: libgf's drawing calls are not there");
        return -1;
    }
    memset(info, 0, sizeof info);
    rc = g_l1qapi.dev_attach(&Q.dev, NULL, info);
    if (rc != 0 || !Q.dev) {
        LOGW(TAG, "quad: RESULT: OFF: gf_dev_attach rc %d", rc);
        return -1;
    }
    for (i = 0; i < L1Q_NSRC; i++)
        if (surf_make(&Q.src[i], Q_SRC_W, Q_SRC_H, L1Q_STRIDE, "source") != 0)
            goto none;
    for (i = 0; i < L1Q_NDST; i++)
        if (surf_make(&Q.dst[i], Q_TEX_W, L1_H, L1_STRIDE, "destination") != 0)
            goto none;
    if (surf_make(&Q.mark, Q_MARK_W, Q_MARK_H, Q_MARK_W * 4u, "marker") != 0)
        goto none;
    rc = g_l1qapi.ctx_create(&Q.ctx);
    if (rc == 0 && Q.ctx)
        rc = g_l1qapi.ctx_surface(Q.ctx, Q.mark.h);
    if (rc != 0 || !Q.ctx) {
        LOGW(TAG, "quad: RESULT: OFF: no drawing context (rc %d)", rc);
        goto gone;
    }
    g_l1qapi.ctx_filter(Q.ctx, 2);
    for (i = 0; i < Q_MARK_W * Q_MARK_H; i++)
        Q.mark.px[i] = 0;                /* no count: they start at 1 */
    Q.objs = 1;
    Q.dead = 0;
    return 0;
none:
    LOGW(TAG, "quad: RESULT: OFF: its surfaces cannot be had (above)");
gone:                                    /* nothing was drawn yet */
    for (i = 0; i < L1Q_NSRC; i++)
        if (Q.src[i].h)
            g_l1qapi.free(Q.src[i].h);
    for (i = 0; i < L1Q_NDST; i++)
        if (Q.dst[i].h)
            g_l1qapi.free(Q.dst[i].h);
    if (Q.mark.h)
        g_l1qapi.free(Q.mark.h);
    memset(Q.src, 0, sizeof Q.src);
    memset(Q.dst, 0, sizeof Q.dst);
    memset(&Q.mark, 0, sizeof Q.mark);
    return -1;
}

/* ---------------- the driver's command list ---------------- */
#ifdef __QNXNTO__
/* Whether len bytes at p are mapped (asked once per page range). */
static int q_mapped(const void *p, unsigned len)
{
    static uintptr_t ok[16];
    static unsigned next;
    uintptr_t a = (uintptr_t)p, pg;
    unsigned i;
    if (!a || (a & 3u))
        return 0;
    for (pg = a & ~(uintptr_t)4095; pg < a + len; pg += 4096) {
        off64_t off;
        size_t contig = 0;
        for (i = 0; i < 16; i++)
            if (ok[i] == pg)
                break;
        if (i < 16)
            continue;
        if (mem_offset64((const void *)pg, NOFD, 4096, &off, &contig) != 0)
            return 0;
        ok[next++ % 16] = pg;
    }
    return 1;
}

static int list_get(gf_handle ctx, struct l1q_list *l)
{
    const char *priv;
    if (!q_mapped(ctx, 12))
        return -1;
    priv = *(const char *const *)((const char *)ctx + 8);
    if (!q_mapped(priv + 104, 44))
        return -1;
    l->base = *(uint32_t *const *)(priv + 104);
    l->room = *(int *const *)(priv + 140);
    l->count = *(int *const *)(priv + 144);
    if (!q_mapped(l->room, 4) || !q_mapped(l->count, 4))
        return -1;
    return 0;
}
#else
static int q_mapped(const void *p, unsigned len) { (void)len; return p != NULL; }
static int list_get(gf_handle ctx, struct l1q_list *l) { return l1q_test_list(ctx, l); }
#endif

#define QUAD_WORDS 55                /* 0xc06c: reserved at once */
#define QUAD_VERT 17                 /* six times 0x30000000, x, y, s, t */
#define QUAD_BACK 80

/* Between the call and the flush, libgf's lock held. The quad just written is found and changed as var says. 0: found
 * (the hardware path), -1: not there, -2: there but not as expected (alpha blending on). */
static int list_patch(unsigned var)
{
    static const struct { short at; uint32_t v; } k_is[] = {
        {0, 0x19010000u}, {2, 0}, {3, 0xf101010au}, {5, 0xf1010108u}, {6, 0x81010300u}, {7, 0x19000000u},
        {9, (uint32_t)Q_SRC_H << 16 | Q_SRC_W}, {10, 0x00050002u}, {11, 0xc1900000u}, {16, 0x21130000u},
        {17, 0x30000000u}, {22, 0x30000000u}, {27, 0x30000000u}, {32, 0x30000000u}, {37, 0x30000000u},
        {42, 0x30000000u}, {47, 0x23000000u}};
    struct l1q_list l;
    uint32_t *q = NULL;
    int k, i, n;
    unsigned j;
    if (list_get(Q.ctx, &l) != 0)
        return -1;
    n = *l.count;
    if (n < QUAD_WORDS || n > 0x100000 || !q_mapped(l.base + (n > QUAD_BACK ? n - QUAD_BACK : 0), (QUAD_BACK + 4) * 4))
        return -1;
    for (k = QUAD_WORDS; k <= QUAD_BACK && k <= n; k++) {
        q = l.base + (n - k);
        for (j = 0; j < sizeof k_is / sizeof k_is[0]; j++)
            if (q[k_is[j].at] != k_is[j].v)
                break;
        if (j == sizeof k_is / sizeof k_is[0])
            break;
    }
    if (k > QUAD_BACK || k > n)
        return -1;
    if (q[4] != 0x20000000u || (q[1] & ~0x10u))
        return -2;
    if (var & V_LINEAR)
        q[1] |= 0x100u;
    if (var & V_SHIFT)
        for (i = 0; i < 6; i++) {        /* 16.16, 1 = the whole texture */
            q[QUAD_VERT + 5 * i + 3] += 0x8000u / Q_SRC_W;
            q[QUAD_VERT + 5 * i + 4] += 0x8000u / Q_SRC_H;
        }
    if (var & V_PATCH) {
        if (*l.room < 16)
            return -2;
        for (i = k - 1; i >= 0; i--)
            q[i + 3] = q[i];
        q[0] = 0xf10200a8u;              /* BLDTU00, BLDTU01, as 0xbf66 .. 0xbfc8 */
        q[1] = 0x00004400u;
        q[2] = 0x00202020u;
        *l.count = n + 3;
        *l.room -= 3;
    }
    return 0;
}

/* ---------------- one drawing (worker) ---------------- */
struct q_time { uint64_t begin, locked, called, sent; };

/* 0 sent: the marker will show mark. Else nothing was drawn, or not by the engine (-1, -2: list_patch). */
static int q_send(int si, int di, unsigned h, unsigned var, uint32_t *mark, struct q_time *t)
{
    int rc, p;
    t->begin = cp_cycles_ns();
    rc = g_l1qapi.begin(Q.ctx);
    t->locked = t->called = t->sent = cp_cycles_ns();
    if (rc != 0)
        return rc;
    rc = g_l1qapi.blitscaled(Q.ctx, Q.src[si].h, Q.dst[di].h, 0, 0, Q_TEX_W, (int)h - 1, 0, 0, Q_TEX_W - 1, L1_H - 1);
    t->called = cp_cycles_ns();
    p = rc == 0 ? list_patch(var) : 0;
    g_l1qapi.flush(Q.ctx);
    if (++Q.n > 0xffffu)
        Q.n = 1;
    *mark = Q.n;
    g_l1qapi.ctx_fgcolor(Q.ctx, 0xff000000u | Q.n << 8 | (Q.n & 0xffu));
    g_l1qapi.rect(Q.ctx, 0, 0, Q_MARK_W - 1, Q_MARK_H - 1);
    g_l1qapi.flush(Q.ctx);
    g_l1qapi.end(Q.ctx);
    t->sent = cp_cycles_ns();
    return rc ? rc : p;
}

/* The marker's last pixel: 16 bits of its count in the two middle bytes. */
static int q_done(uint32_t mark)
{
    return ((Q.mark.px[(Q_MARK_H - 1) * Q_MARK_W + Q_MARK_W - 1] >> 8) & 0xffffu) == mark;
}

/* ---------------- checking pixels ---------------- */
static uint32_t q_word(uint32_t seed, unsigned x, unsigned y)
{
    uint32_t v = (x * 0x9e3779b1u) ^ (y * 0x85ebca77u) ^ seed;
    v ^= v >> 15;
    v *= 0x2c1b3c6du;
    return v ^ v >> 12;
}

/* Where screen line y samples the source, in lines (0 = the middle of the first), times 960: 2 y (h - 1) + this. The
 * engine may take a pixel's middle or its corner, and texels likewise: the test finds out. */
static int cand_off(int c, unsigned h)
{
    switch (c) {
    case 0: return (int)h - 1 - 480;
    case 1: return -480;
    case 2: return 0;
    default: return (int)h - 1;
    }
}
#define Q_CANDS 4
static const char *const k_cand[Q_CANDS] = {"pixel middle, texel middle", "pixel corner, texel middle",
                                            "pixel corner, texel corner", "pixel middle, texel corner"};

static int q_floor(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

/* The source lines that may be in screen line y (first, last). */
static void q_rows(unsigned y, unsigned h, int linear, int c, int *r0, int *r1)
{
    int v = 2 * (int)y * ((int)h - 1) + cand_off(c, h), top = (int)h - 1;
    if (linear) {
        *r0 = q_floor(v - 120, 960);     /* 1/8 line for the engine's own precision */
        *r1 = q_floor(v + 120, 960) + 1;
    } else {
        *r0 = q_floor(v + 480 - 60, 960);
        *r1 = q_floor(v + 480 + 60, 960);
    }
    *r0 = *r0 < 0 ? 0 : *r0 > top ? top : *r0;
    *r1 = *r1 < 0 ? 0 : *r1 > top ? top : *r1;
}

/* Bytes of out that cannot come from the source words s[0..n-1] of the same column: a mask of byte lanes. */
static unsigned q_wrong(uint32_t out, const uint32_t *s, int n, int linear)
{
    unsigned lane, bad = 0;
    int i;
    for (lane = 0; lane < 4; lane++) {
        int o = (int)(out >> (8 * lane) & 0xffu), lo = 255, hi = 0, hit = 0;
        for (i = 0; i < n; i++) {
            int v = (int)(s[i] >> (8 * lane) & 0xffu);
            hit |= v == o;
            lo = v < lo ? v : lo;
            hi = v > hi ? v : hi;
        }
        if (linear ? o < lo - 2 || o > hi + 2 : !hit)
            bad |= 1u << lane;
    }
    return bad;
}

struct q_judge { unsigned words, bad[4], blend; };

/* The words of destination 0 that the ways of drawing are judged by, read once: every Q_XSTEP-th of every line. */
#define Q_XSTEP 64u
static uint32_t g_few[L1_H * (Q_TEX_W / Q_XSTEP)];

static void q_few(void)
{
    unsigned x, y, n = 0;
    for (y = 0; y < L1_H; y++)
        for (x = y % Q_XSTEP; x < Q_TEX_W; x += Q_XSTEP)
            g_few[n++] = Q.dst[0].px[y * (L1_STRIDE / 4u) + x];
}

/* The pattern of seed, h lines stretched, against g_few (few) or all of destination di. blend: words with bytes that are
 * none of the lines' own values (interpolated). */
static void q_check(int di, uint32_t seed, unsigned h, int linear, int c, int few, struct q_judge *g)
{
    unsigned x, y, i, xstep = few ? Q_XSTEP : 1u, at = 0;
    memset(g, 0, sizeof *g);
    for (y = 0; y < L1_H; y++) {
        volatile uint32_t *p = Q.dst[di].px + y * (L1_STRIDE / 4u);
        int r0, r1, r;
        q_rows(y, h, linear, c, &r0, &r1);
        for (x = y % xstep; x < Q_TEX_W; x += xstep) {
            uint32_t s[4], o = few ? g_few[at++] : p[x];
            unsigned bad;
            int n = 0;
            for (r = r0; r <= r1 && n < 4; r++)
                s[n++] = q_word(seed, x, (unsigned)r);
            bad = q_wrong(o, s, n, linear);
            for (i = 0; i < 4; i++)
                g->bad[i] += bad >> i & 1u;
            if (linear && !bad && q_wrong(o, s, n, 0))
                g->blend++;
            g->words++;
        }
        if (!few && y % 16 == 15)
            q_sleep();                   /* reads over PCI are slow, and hold up the bus */
    }
}

static unsigned q_sum(const struct q_judge *g) { return g->bad[0] + g->bad[1] + g->bad[2] + g->bad[3]; }

static void q_fill(int si, uint32_t seed, unsigned y0, unsigned y1)
{
    unsigned x, y;
    for (y = y0; y < y1; y++) {
        volatile uint32_t *p = Q.src[si].px + y * (L1Q_STRIDE / 4u);
        for (x = 0; x < Q_TEX_W; x++)
            p[x] = q_word(seed, x, y);
        if (y % 16 == 15)
            q_sleep();
    }
}

/* ---------------- the self-test (worker) ---------------- */
/* A drawing, waited for (spin: for the time). 0, -1 no hardware path, -2 the list is not as expected, 1 not done in a
 * second, 2 libgf refused. */
static int t_draw(int si, int di, unsigned var, struct q_time *t, uint64_t *done)
{
    uint32_t mark = 0;
    long long t0;
    int rc = q_send(si, di, Q_TEST_H, var, &mark, t);
    if (rc > 0)
        LOGW(TAG, "quad: libgf rc %d", rc);
    if (rc != 0 && mark == 0)
        return 2;
    for (t0 = q_ms(); !q_done(mark);) {
        if (q_ms() - t0 > 1000)
            return 1;
        if (q_ms() - t0 > 40)
            q_sleep();
    }
    *done = cp_cycles_ns();
    return rc > 0 ? 2 : rc;
}

static const char *t_why(int rc)
{
    return rc == -1 ? "no textured quad in the driver's list: drawn by the CPU" :
           rc == -2 ? "the driver's list is not as expected" :
           rc == 1 ? "the engine did not finish in 1 s" : "libgf refused the drawing";
}

static int cmp_d(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return x < y ? -1 : x > y;
}

static int self_test(void)
{
    static const struct { unsigned var; const char *name; } k_v[] = {
        {V_PATCH | V_LINEAR, "interpolating"}, {V_PATCH | V_LINEAR | V_SHIFT, "interpolating, half a texel on"},
        {V_PATCH, "nearest line"}, {V_PATCH | V_SHIFT, "nearest line, half a texel on"},
        {0, "as the driver has it"}};
    struct q_judge g;
    struct q_time t;
    uint64_t done = 0;
    double eng[Q_REPEATS], sorted[Q_REPEATS], sum = 0, lockw = 0, lock_max = 0;
    unsigned v, i, stale = 0;
    int rc, c, chosen = -1;
    long long t0 = q_ms();

    LOGI(TAG, "quad: self-test: %dx%d -> %dx%d off the screen, nothing visible changes", Q_TEX_W * 2, Q_TEST_H, L1_W,
         L1_H);
    q_fill(0, 1u, 0, Q_TEST_H + 1);
    for (v = 0; v < sizeof k_v / sizeof k_v[0]; v++) {
        unsigned best = ~0u;
        int bc = 0, bl = 0, l;
        LOGI(TAG, "quad: drawing (%s)", k_v[v].name);
        for (i = 0; i < L1_H; i++)       /* what an undone or partial drawing leaves is not the last one's */
            for (c = (int)(i % Q_XSTEP); c < Q_TEX_W; c += (int)Q_XSTEP)
                Q.dst[0].px[i * (L1_STRIDE / 4u) + (unsigned)c] = 0x5a5a5a5au;
        rc = t_draw(0, 0, k_v[v].var, &t, &done);
        if (rc != 0) {
            LOGW(TAG, "quad: RESULT: OFF: %s (%s; call %.1f ms)", t_why(rc), k_v[v].name, q_dms(t.locked, t.called));
            return -1;
        }
        if (q_dms(t.locked, t.called) > Q_SW_MS) {
            LOGW(TAG, "quad: RESULT: OFF: the call took %.0f ms: drawn by the CPU", q_dms(t.locked, t.called));
            return -1;
        }
        memset(&g, 0, sizeof g);
        q_few();
        for (l = 0; l < 2; l++)
            for (c = 0; c < Q_CANDS; c++) {
                struct q_judge x;
                q_check(0, 1u, Q_TEST_H, l, c, 1, &x);
                if (q_sum(&x) < best) {
                    best = q_sum(&x);
                    g = x;
                    bc = c;
                    bl = l;
                }
            }
        LOGI(TAG, "quad: %s: lines %s, %s; %u words looked at, wrong bytes Cb %u Y0 %u Cr %u Y1 %u, interpolated %u; "
                  "engine %.2f ms, call %.2f ms, lock %.2f ms", k_v[v].name, bl ? "interpolated" : "repeated", k_cand[bc],
             g.words, g.bad[0], g.bad[1], g.bad[2], g.bad[3], g.blend, q_dms(t.sent, done), q_dms(t.locked, t.called),
             q_dms(t.begin, t.locked));
        if (chosen < 0 && best <= g.words * 4 / 1000) {
            chosen = (int)v;
            Q.var = k_v[v].var;
            Q.cand = bc;
            Q.linear = bl;
        }
    }
    if (chosen < 0) {
        LOGW(TAG, "quad: RESULT: OFF: no way of drawing gave the right bytes (above)");
        return -1;
    }
    rc = t_draw(0, 1, Q.var, &t, &done);
    if (rc != 0) {
        LOGW(TAG, "quad: RESULT: OFF: %s", t_why(rc));
        return -1;
    }
    q_check(1, 1u, Q_TEST_H, Q.linear, Q.cand, 0, &g);
    LOGI(TAG, "quad: %s, all %u words: wrong bytes Cb %u Y0 %u Cr %u Y1 %u", k_v[chosen].name, g.words, g.bad[0], g.bad[1],
         g.bad[2], g.bad[3]);
    if (q_sum(&g) > g.words * 4 / 1000) {
        LOGW(TAG, "quad: RESULT: OFF: wrong bytes in the whole picture");
        return -1;
    }
    /* The time, and whether a source written again is read again (the engine has a texture cache). */
    q_fill(1, 1u, 0, Q_TEST_H + 1);
    q_fill(2, 1u, 0, Q_TEST_H + 1);
    for (i = 0; i < Q_REPEATS; i++) {
        unsigned r0 = 16 * (i % 16), y;
        double lw;
        q_fill((int)(i % 3), 100u + i, r0, r0 + 8);
        rc = t_draw((int)(i % 3), (int)(i & 1), Q.var, &t, &done);
        if (rc != 0) {
            LOGW(TAG, "quad: RESULT: OFF: %s (repeat %u)", t_why(rc), i);
            return -1;
        }
        eng[i] = q_dms(t.sent, done);
        lw = q_dms(t.begin, t.locked);
        sum += eng[i];
        lockw += lw;
        lock_max = lw > lock_max ? lw : lock_max;
        for (y = 0; y < L1_H; y++) {
            int a, b, k, n = 0;
            uint32_t s[4];
            unsigned x = (y * 37u) % Q_TEX_W;
            q_rows(y, Q_TEST_H, Q.linear, Q.cand, &a, &b);
            if (a < (int)r0 || b >= (int)r0 + 8)
                continue;
            for (k = a; k <= b && n < 4; k++)
                s[n++] = q_word(100u + i, x, (unsigned)k);
            stale += q_wrong(Q.dst[i & 1].px[y * (L1_STRIDE / 4u) + x], s, n, Q.linear) != 0;
        }
        q_fill((int)(i % 3), 1u, r0, r0 + 8);
        q_sleep();
    }
    memcpy(sorted, eng, sizeof sorted);
    qsort(sorted, Q_REPEATS, sizeof sorted[0], cmp_d);
    rc = stale == 0 && sorted[0] <= Q_MIN_MS && sorted[Q_REPEATS / 2] <= Q_MEDIAN_MS;
    LOGI(TAG, "quad: RESULT: %s: bytes right, lines %s (%s); engine min %.2f median %.2f avg %.2f max %.2f ms over %d "
              "(limits %.0f and %.0f), lock wait avg %.2f max %.2f ms, old lines seen %u, test %lld ms",
         rc ? "OK, the picture is stretched to the full screen" : stale ? "OFF, the engine reads old lines" :
                                                                          "OFF, too slow",
         Q.linear ? "interpolated" : "repeated", k_v[chosen].name, sorted[0], sorted[Q_REPEATS / 2], sum / Q_REPEATS,
         sorted[Q_REPEATS - 1], Q_REPEATS, Q_MIN_MS, Q_MEDIAN_MS, lockw / Q_REPEATS, lock_max, stale, q_ms() - t0);
    return rc ? 0 : -1;
}

/* ---------------- the worker ---------------- */
static void q_prio(int p)
{
#ifdef __QNXNTO__
    struct sched_param sp;
    int policy;
    memset(&sp, 0, sizeof sp);
    pthread_getschedparam(pthread_self(), &policy, &sp);
    sp.sched_priority = p;
    pthread_setschedparam(pthread_self(), SCHED_RR, &sp);
#else
    (void)p;
#endif
}

static void *q_main(void *arg)
{
    int guard = guard_check();
    (void)arg;
    pthread_mutex_lock(&Q.lock);
    for (;;) {
        if (Q.test_want) {
            int ok;
            Q.testing = 1;
            Q.test_want = 0;
            pthread_mutex_unlock(&Q.lock);
            ok = 0;
            if (guard == 0) {
                q_prio(Q_TEST_PRIO);
                guard_write('T', g_died);
                ok = objs_get() == 0 && self_test() == 0;
                guard_write('I', g_died);
                q_prio(Q_LIVE_PRIO);
            }
            pthread_mutex_lock(&Q.lock);
            Q.testing = 0;
            Q.live_is = 0;
            if (!Q.test_want) {
                Q.off = 0;
                Q.ready = ok;
            }
        } else if (Q.live_want != Q.live_is) {
            int on = Q.live_is = Q.live_want;
            pthread_mutex_unlock(&Q.lock);
            guard_write(on ? 'L' : 'I', g_died);
            pthread_mutex_lock(&Q.lock);
        } else if (Q.job == J_ORDER) {
            int s = Q.jsrc, d = Q.jdst, rc;
            unsigned h = Q.jh;
            uint32_t mark = 0;
            struct q_time t;
            pthread_mutex_unlock(&Q.lock);
            rc = q_send(s, d, h, Q.var, &mark, &t);
            pthread_mutex_lock(&Q.lock);
            Q.j_begin = t.begin;
            Q.j_locked = t.locked;
            Q.j_sent = t.sent;
            Q.j_rc = rc;
            Q.jn = mark;
            Q.job = rc ? J_FAILED : J_SENT;
        } else {
            pthread_cond_wait(&Q.cond, &Q.lock);
        }
    }
    return NULL;
}

/* ---------------- the route's side ---------------- */
void l1_quad_start(void)
{
    pthread_t t;
    pthread_mutex_lock(&Q.lock);
    Q.ready = 0;
    Q.live_want = 0;
    Q.front = -1;
    Q.bad = 0;
    Q.avg_n = 0;
    Q.avg_sum = 0;
    memset(&Q.st, 0, sizeof Q.st);
    if (!Q.up) {
        if (pthread_create(&t, NULL, q_main, NULL) != 0) {
            LOGW(TAG, "quad: RESULT: OFF: no thread for it");
            pthread_mutex_unlock(&Q.lock);
            return;
        }
        pthread_detach(t);               /* for the process, idle on Q.cond */
        Q.up = 1;
    }
    Q.test_want = 1;
    pthread_cond_signal(&Q.cond);
    pthread_mutex_unlock(&Q.lock);
}

int l1_quad_ready(void) { return Q.ready && !Q.off && !Q.test_want && !Q.testing; }
uint32_t l1_quad_src_bus(int i) { return Q.src[i].bus; }

gf_handle l1_quad_dst(int i, uint32_t *da)
{
    *da = Q.dst[i].da;
    return Q.dst[i].h;
}

void l1_quad_live(int on)
{
    if (!Q.up)
        return;
    pthread_mutex_lock(&Q.lock);
    if (Q.live_want != on) {
        Q.live_want = on;
        pthread_cond_signal(&Q.cond);
    }
    pthread_mutex_unlock(&Q.lock);
}

void l1_quad_give_up(const char *why)
{
    if (Q.off || !Q.ready)
        return;
    Q.off = 1;
    LOGW(TAG, "quad: GIVEN UP: %s: the picture is shown small from here on (until CarPlay is opened again)", why);
}

/* A picture that did not work out: 1, or 2 with too many of them. */
static int q_bad(const char *why)
{
    long long now = q_ms();
    if (!Q.bad || now - Q.bad_ms > Q_BAD_MS) {
        Q.bad = 0;
        Q.bad_ms = now;
    }
    if (++Q.bad >= Q_BAD_MAX) {
        l1_quad_give_up(why);
        return 2;
    }
    LOGW(TAG, "quad: %s (%u of %d)", why, Q.bad, Q_BAD_MAX);
    return 1;
}

/* A few words of the finished picture against the source's lines they come from. The DSP does not write this source
 * before the next acknowledgement. 1: right. */
static int q_sample(int si, int di, unsigned h)
{
    unsigned i, bad = 0;
    for (i = 0; i < 6; i++) {
        unsigned y = (Q.pics * 7u + i * 83u) % L1_H, x = (Q.pics * 13u + i * 101u) % Q_TEX_W;
        uint32_t s[4];
        int a, b, n = 0;
        q_rows(y, h, Q.linear, Q.cand, &a, &b);
        for (; a <= b && n < 4; a++)
            s[n++] = Q.src[si].px[(unsigned)a * (L1Q_STRIDE / 4u) + x];
        bad += q_wrong(Q.dst[di].px[y * (L1_STRIDE / 4u) + x], s, n, Q.linear) != 0;
    }
    return bad == 0;
}

int l1_quad_draw(int src, unsigned h, int *dst)
{
    long long t0 = q_ms();
    uint64_t done;
    double e, w;
    int d = Q.front == 0 ? 1 : 0;
    if (!l1_quad_ready())
        return 2;
    if (src < 0 || src >= L1Q_NSRC || h < L1Q_H_MIN || h > L1Q_H_MAX)
        return q_bad("a picture that does not fit");
    pthread_mutex_lock(&Q.lock);
    if (Q.job == J_ORDER) {              /* still not back from an earlier one: libgf's lock */
        pthread_mutex_unlock(&Q.lock);
        l1_quad_give_up("libgf's drawing lock is not to be had");
        return 2;
    }
    Q.jsrc = src;
    Q.jdst = d;
    Q.jh = h;
    Q.job = J_ORDER;
    pthread_cond_signal(&Q.cond);
    pthread_mutex_unlock(&Q.lock);
    for (;;) {
        int j;
        pthread_mutex_lock(&Q.lock);
        j = Q.job;
        pthread_mutex_unlock(&Q.lock);
        if (j == J_FAILED) {
            char why[96];
            if (Q.j_rc < 0) {
                l1_quad_give_up(t_why(Q.j_rc));
                return 2;
            }
            snprintf(why, sizeof why, "libgf refused a drawing (rc %d)", Q.j_rc);
            return q_bad(why);
        }
        if (j == J_SENT && q_done(Q.jn))
            break;
        if (q_ms() - t0 > Q_WAIT_MS)
            return q_bad(j == J_SENT ? "the engine did not finish a picture in time"
                                     : "libgf's drawing lock was not free in time");
        q_sleep();
    }
    done = cp_cycles_ns();
    e = q_dms(Q.j_sent, done);
    w = q_dms(Q.j_begin, Q.j_locked);
    Q.avg_sum += e + w;
    if (++Q.avg_n >= Q_AVG_N) {
        double avg = Q.avg_sum / Q.avg_n;
        Q.avg_n = 0;
        Q.avg_sum = 0;
        if (avg > Q_AVG_MS) {
            l1_quad_give_up("the engine and its lock took over 20 ms a picture over 50 pictures");
            return 2;
        }
    }
    if (!Q.st.n || e < Q.st.eng_min)
        Q.st.eng_min = e;
    if (e > Q.st.eng_max)
        Q.st.eng_max = e;
    if (w > Q.st.lock_max)
        Q.st.lock_max = w;
    Q.st.eng += e;
    Q.st.lockw += w;
    Q.st.n++;
    if (Q.pics++ % 10 == 0 && !q_sample(src, d, h))
        return q_bad("wrong bytes in a stretched picture");
    *dst = d;
    return 0;
}

void l1_quad_front(int dst) { Q.front = dst; }

void l1_quad_shown(double lat_ms)
{
    long long now = q_ms();
    if (!Q.st.t0)
        Q.st.t0 = now;
    else
        Q.st.shown++;
    if (lat_ms >= 0) {
        Q.st.lat += lat_ms;
        Q.st.lat_n++;
        if (lat_ms > Q.st.lat_max)
            Q.st.lat_max = lat_ms;
    }
    if (now - Q.st.t0 < Q_STATS_MS)
        return;
    LOGI(TAG, "quad: %.1f pictures/s stretched | engine min %.1f avg %.1f max %.1f ms, lock wait avg %.2f max %.2f ms | "
              "arrival-to-flip avg %.0f max %.0f ms (%u in %.1f s)",
         Q.st.shown * 1000.0 / (double)(now - Q.st.t0), Q.st.eng_min, Q.st.n ? Q.st.eng / Q.st.n : 0.0, Q.st.eng_max,
         Q.st.n ? Q.st.lockw / Q.st.n : 0.0, Q.st.lock_max, Q.st.lat_n ? Q.st.lat / Q.st.lat_n : 0.0, Q.st.lat_max,
         Q.st.shown, (double)(now - Q.st.t0) / 1000.0);
    memset(&Q.st, 0, sizeof Q.st);
    Q.st.t0 = now;
}

#undef TAG
