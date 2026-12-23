/* The capture-mode stretch ("2" in CPLSET/l1scale.on), a part of l1_layer.c: included there once, after cap_dump(), and
 * using its statics. An experiment.
 *
 * Carmine enlarges what L1 reads from the capture buffer (L1M.L1CS = 1). So L1 is put in capture mode with the capture
 * itself off (VCM.VIE = 0) and the capture buffer's address on our own surface: CBM.SBUF (single buffer, "the host CPU
 * manages frame", manual 8.5.4), CBOA = CBLA = the surface. A flip writes the next surface there. The display says in
 * CBDA0 (the same address as L1DA, read-only while L1CS = 1) which address it shows: only when that is the new one and
 * a vsync has passed is the DSP told that the old surface is free. The manual describes SBUF for the capture's writes
 * and its vsync; what the display does with no capture running is what this tries, in steps (CMS_*), each once:
 *   1 SBUF, 2 the same again (a second 0 -> 1 edge of L1CS), 3 the normal ring mode with a ring inside our surface,
 *   4 CBDA0 stays at one of OUR surfaces' first bytes: all pictures go there (rgb_route.c configures the DSP so),
 *   5 given up: the small picture, L1CS = 0.
 * An address that is not exactly one of our surfaces' is never used: the DSP would write into BMW's memory.
 *
 * The camera uses the same capture unit. Rules:
 *  - Started only with VIE = 0, the unit's clock on, no single-buffer mode of someone else's, and a stride with which a
 *    whole PAL frame (576 lines) ends inside our surface: a capture that starts before we are gone spoils our picture and
 *    nothing else.
 *  - Six registers are written: CBM, CBOA, CBLA, CSC, CMSS, CMDS. All are saved before the first write, also in
 *    CPL_L1CAP_SAVE (RAM), for the next start after a kill (cap_repair_locked). No file, no start.
 *  - They go back before the capture is bound again, on every way out, and are read back. Two sets, each all or none:
 *    where the capture writes (CBM, CBOA, CBLA) and the scale (CSC, CMSS, CMDS: scale_restore_locked). Two, because BMW's
 *    driver programs the second for each video but (as far as known) the first only once: another writer's scale must not
 *    leave the camera's buffer in our surface.
 *  - VIE on while we hold L1, or a value of someone else's in the registers: L1 is handed back at once, and this mode is
 *    over until CarPlay is opened again. Looked at in each flip, each wait, and every 10 ms or so in between (l1_timer).
 *  - A thread that wants L1 (the camera's list) does not wait for the end of a wait of ours (g_l1_hurry).
 *  - L1 switched off or set up otherwise by layermanager during a wait says nothing about the chip: not counted against
 *    the step, tried again (CAP_TAKEN_MAX times in a row).
 *  - A fatal signal puts them back without the lock (cap_emergency); the thread that has it sees that after its own next
 *    write and takes that write back. */

#include <fcntl.h>

enum { CMS_SBUF = 1, CMS_EDGE, CMS_RING, CMS_SINGLE, CMS_SMALL };
static const char *const k_cms[] = {"-", "1 single buffer mode", "2 second L1CS edge", "3 ring mode",
                                    "4 one frozen surface", "5 small picture"};

#define CAP_ENTER_MS 100             /* the wait for CBDA0 at a start of capture mode */
#define CAP_FLIP_MS 50               /* and at a flip */
#define CAP_FLIP_FAILS 3             /* flips in a row not followed, once some were: the next step */
#define CAP_PROVEN 3                 /* flips followed: said to work */
#define CAP_TAKEN_MAX 5              /* waits in a row spoilt by layermanager; after that they count as failed */
#define CAP_AGAIN_MS 40              /* the wait for the second write of L1DA (cap_exit_locked) */
#define CAP_SLOW_MS 20.0             /* CBOA to CBDA0 on average: more than one vsync (16.7 ms) */
#define CAP_LAG_MS 100               /* our own registers may read back as before for this long */
#define CAP_LOG_FLIPS 8              /* each logged, then a summary every CAP_SUM_FLIPS */
#define CAP_SUM_FLIPS 250
#define CAP_IN_FLIGHT_MS 80          /* a capture's frame under way ends (two PAL fields and a half) */

/* CPL_L1CAP_SAVE: what the registers held before us and what we put there. RAM, so gone with a reboot. */
struct cap_file {
    uint32_t magic, len, up_s;       /* up_s: seconds since the CIC's start (CLOCK_MONOTONIC) */
    uint32_t saved[6];               /* CBM CBOA CBLA CSC CMSS CMDS */
    uint32_t cbm[2], da[L1_NSURF], lim, sc[3];   /* ours: CBM (SBUF, ring), CBOA, CBLA - CBOA in the ring, CSC.. */
    uint32_t sum;
};
#define CAP_FILE_MAGIC 0x43504c31u
static const char *g_cap_file = CPL_L1CAP_SAVE;

static struct {
    int sel;                         /* "2" in l1scale.on at this set-up, registers mapped */
    int step;                        /* CMS_*, only ever upwards in a route */
    int elig;                        /* the front picture can be stretched: its size and values */
    unsigned w, h;
    struct l1_scale s;
    volatile int live;               /* L1CS = 1 is ours */
    volatile int put;                /* saved[] valid, CBM / CBOA / CBLA (may) hold ours */
    volatile int sc_put;             /* CSC, CMSS, CMDS (may) hold ours: until they are back, longer than L1S.sc.put */
    volatile int dead;               /* a signal handler has put them back: never written again in this process */
    int lost;                        /* scale_give_up_locked: someone else's scale values */
    uint32_t saved[3], cbm, lim, cur;   /* CBM CBOA CBLA before us; ours: CBM, CBLA - CBOA, CBOA */
    uint32_t da[L1_NSURF];           /* our surfaces when they were written */
    uint32_t mark;                   /* L1DA meanwhile: an address of ours that CBOA never gets */
    long long odd_ms;                /* the registers read back neither as now nor as before since then */
    int gone;                        /* the last wait: L1 was off or not set up as ours */
    int taken;                       /* such waits since a flip was followed */
    int slow_told;
    int vie;                         /* a wait ended because VIE is on */
    long long vie_ms;                /* put back with VIE on at that time */
    int frozen;                      /* surface CBDA0 stayed at in single buffer mode, -1 none */
    int want_single, single, single_next;   /* CMS_SINGLE: the surface; as the DSP is configured now / from the next flip */
    uint32_t stride, stride_next;    /* the front surface's rows; 0: L1_STRIDE */
    int fails, told;
    unsigned long flips, bad, bad_logged, early, drift;
    double lat_sum, lat_min, lat_max;
    unsigned long lat_n, sum_n;      /* since the last summary: flips timed, flips followed */
    long long sum_ms;
    volatile uint32_t *ctl, *com;    /* clock enables; VCCC's page */
    long long sample_ms;
    int samples, sampled;
    uint32_t sample[12];
} CM = {.frozen = -1, .want_single = -1, .single = -1, .single_next = -1};

/* How many threads want the lock to hand back: a wait of ours ends early. A count: the first of two that gets the lock
 * must not cancel the other's wish. Its own lock, held for the addition only. */
static volatile int g_l1_hurry;
static pthread_mutex_t g_l1_hurry_m = PTHREAD_MUTEX_INITIALIZER;

static void cap_hurry(int d)
{
    pthread_mutex_lock(&g_l1_hurry_m);
    g_l1_hurry += d;
    pthread_mutex_unlock(&g_l1_hurry_m);
}
static void l1_lock_hurry(void)
{
    cap_hurry(1);
    pthread_mutex_lock(&g_l1m);
    cap_hurry(-1);
}

static void scale_put_locked(void);
static void scale_restore_locked(const char *why, int quiet);
static unsigned sc_foreign(uint32_t *now, int held);
static void cap_scale_back(void);
static void handback_locked(const char *why);
static void auto_back_locked(const char *why, int again);

#ifndef __QNXNTO__
static uint32_t g_test_vccc;
#endif

static uint32_t cap_stride(void) { return CM.stride ? CM.stride : L1_STRIDE; }
static uint32_t cap_l1m(void)
{
    return L1M_C | L1M_YC | (CM.live ? L1M_CS : 0u) | ((cap_stride() / 64u) << 16);
}
/* L1DA for the front picture; in capture mode it is not used by the hardware, and set apart from every CBOA so that
 * CBDA0 (read at the same place) cannot be mistaken for it. */
static uint32_t cap_da(void)
{
    return CM.live ? CM.mark : L1S.da[CM.single >= 0 ? CM.single : L1S.front];
}
static uint32_t cap_buf_reg(int i)
{
    volatile uint32_t *c = L1S.sc.cap;
    return i == 0 ? c[CAPR_CBM] & CBM_MASK : (c[i == 1 ? CAPR_CBOA : CAPR_CBLA] & CAP_ADDR_MASK);
}
static int cap_vie(void) { return (L1S.sc.cap[CAPR_VCM] & VCM_VIE) != 0; }

/* The clock enables, looked at before each read of a unit that may be off. */
static uint32_t cap_cken(void)
{
#ifdef __QNXNTO__
    return CM.ctl ? CM.ctl[CTLR_CKEN] : 0;
#else
    return g_test_cken;
#endif
}
static int cap_vccc(uint32_t *v)
{
    if (!(cap_cken() & CTL_CKEN_WB))
        return 0;
#ifdef __QNXNTO__
    if (!CM.com)
        return 0;
    *v = CM.com[COMR_VCCC];
#else
    *v = g_test_vccc;
#endif
    return 1;
}

static void cap_maps(void)
{
#ifdef __QNXNTO__
    struct cpr_bar b;
    void *p;
    cpr_bar3(&b);
    if (!b.valid)
        return;
    if (!CM.ctl && b.size >= L1_REG_CTL + L1_REG_SPAN) {
        p = mmap_device_memory(NULL, L1_REG_SPAN, PROT_READ | PROT_NOCACHE, 0, b.cpu + L1_REG_CTL);
        if (p != MAP_FAILED)
            CM.ctl = p;
    }
    if (!CM.com && b.size >= L1_REG_COMMON + L1_REG_SPAN) {
        p = mmap_device_memory(NULL, L1_REG_SPAN, PROT_READ | PROT_NOCACHE, 0, b.cpu + L1_REG_COMMON);
        if (p != MAP_FAILED)
            CM.com = p;
    }
#endif
}

/* All registers of interest, one line. */
static void cap_state_log(const char *when)
{
    volatile uint32_t *c = L1S.sc.cap, *r = L1S.regs;
    uint32_t vccc = 0;
    int have = cap_vccc(&vccc);
    LOGI(TAG, "capmode: %s: VCM %08x CSC %08x CBM %08x CBOA %08x CBLA %08x CISTR %08x CIEND %08x CHP %08x CLPF %08x CMSS "
              "%08x CMDS %08x CVCNT %u | L1M %08x CBDA0/L1DA %08x +38 %08x L1EM %08x L1WP %08x L1WS %08x DCM1 %08x "
              "DCM2 %x | VCCC %08x%s CKEN %03x",
         when, (unsigned)c[CAPR_VCM], (unsigned)c[CAPR_CSC], (unsigned)c[CAPR_CBM], (unsigned)c[CAPR_CBOA],
         (unsigned)c[CAPR_CBLA], (unsigned)c[CAPR_CISTR], (unsigned)c[CAPR_CIEND], (unsigned)c[CAPR_CHP],
         (unsigned)c[CAPR_CLPF], (unsigned)c[CAPR_CMSS], (unsigned)c[CAPR_CMDS], (unsigned)(c[CAPR_CVCNT] & 0xffffu),
         r ? (unsigned)r[L1R_L1M] : 0u, r ? (unsigned)r[L1R_L1DA] : 0u, r ? (unsigned)r[L1R_L1DA2] : 0u,
         r ? (unsigned)r[L1R_L1EM] : 0u, r ? (unsigned)r[L1R_L1WP] : 0u, r ? (unsigned)r[L1R_L1WS] : 0u,
         r ? (unsigned)r[L1R_DCM1] : 0u, r ? (unsigned)(r[L1R_DCM2] & 3u) : 0u, (unsigned)vccc, have ? "" : " (not read)",
         (unsigned)cap_cken());
}

static int cap_ours_addr(uint32_t a)
{
    int i;
    for (i = 0; i < L1_NSURF; i++)
        if (CM.da[i] && a == CM.da[i])
            return i;
    return -1;
}

/* What an address in CBDA0 is, for the log. */
static const char *cap_what(uint32_t v, uint32_t want)
{
    int i;
    if (v == want)
        return "the requested one";
    if (v == 0)
        return "ZERO";
    if (v == CM.mark)
        return "L1DA's own value: the register does not show CBDA0";
    if ((i = cap_ours_addr(v)) >= 0)
        return i == 0 ? "FROZEN at our surface 0" : i == 1 ? "FROZEN at our surface 1" : "FROZEN at our surface 2";
    for (i = 0; i < L1_NSURF; i++)
        if (v - CM.da[i] < (uint32_t)L1_H * L1_STRIDE)
            return "inside one of our surfaces, not its start";
    if (v >= (CM.saved[1] & CAP_ADDR_MASK) && v < (CM.saved[2] & CAP_ADDR_MASK) + 0x1000u)
        return "FOREIGN: inside BMW's capture ring";
    return "FOREIGN";
}

/* ---------------- the file ---------------- */
static uint32_t cap_sum(const struct cap_file *f)
{
    const uint32_t *w = (const uint32_t *)f;
    uint32_t s = 0x811c9dc5u;
    unsigned i;
    for (i = 0; i < sizeof *f / 4u - 1u; i++)
        s = (s ^ w[i]) * 0x01000193u;
    return s;
}

static int cap_file_write(void)
{
    struct cap_file f;
    int i, fd, ok;
    memset(&f, 0, sizeof f);
    f.magic = CAP_FILE_MAGIC;
    f.len = sizeof f;
    f.up_s = (uint32_t)(l1_now_ms() / 1000);
    for (i = 0; i < 3; i++) {
        f.saved[i] = CM.saved[i];
        f.saved[3 + i] = sc_reg(i);
        f.sc[i] = CM.s.v[i];
    }
    f.cbm[0] = CM.cbm | CBM_SBUF;
    f.cbm[1] = CM.cbm & ~CBM_SBUF;
    for (i = 0; i < L1_NSURF; i++)
        f.da[i] = CM.da[i];
    f.lim = CM.lim;
    f.sum = cap_sum(&f);
    fd = open(g_cap_file, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0)
        return -1;
    ok = write(fd, &f, sizeof f) == (ssize_t)sizeof f;
    if (close(fd) != 0 || !ok) {
        unlink(g_cap_file);
        return -1;
    }
    return 0;
}

/* ---------------- back ---------------- */
/* CBM / CBOA / CBLA from before us. now: as read. With another writer's bits in CBM beside our stride only the
 * stride and SBUF go back. The addresses first, still in single buffer mode: with a capture running, its next frame
 * then starts at BMW's address and ends (576 lines of our stride) inside BMW's ring. */
static void cap_buf_write(uint32_t now_cbm, uint32_t our_cbm, const uint32_t *saved)
{
    volatile uint32_t *c = L1S.sc.cap;
    uint32_t keep = CBM_SBUF | CBM_CBW_MASK;
    c[CAPR_CBOA] = saved[1];
    c[CAPR_CBLA] = saved[2];
    c[CAPR_CBM] = !((now_cbm ^ our_cbm) & CBM_MASK & ~CBM_SBUF) || now_cbm == (saved[0] & CBM_MASK)
                      ? saved[0] : (now_cbm & ~keep) | (saved[0] & keep);
}

/* 1: all three hold what we wrote or what was there before (a write of ours cut short or still under way), 0: the set
 * is someone else's. da, lim, cbw: ours. *any: at least one is ours. */
static int cap_buf_ours(const uint32_t *now, const uint32_t *da, uint32_t lim, uint32_t cbw, const uint32_t *saved,
                        int *any)
{
    int i, a = 0, l = 0, m = (now[0] & CBM_CBW_MASK) == cbw;
    for (i = 0; i < L1_NSURF; i++) {
        a |= da[i] && now[1] == da[i];
        l |= da[i] && (now[2] == da[i] || (lim && now[2] == da[i] + lim));
    }
    *any = a || l || m;
    return (a || now[1] == (saved[1] & CAP_ADDR_MASK)) && (l || now[2] == (saved[2] & CAP_ADDR_MASK)) &&
           (m || now[0] == (saved[0] & CBM_MASK));
}

/* quiet: in a signal handler. */
static void cap_restore_locked(const char *why, int quiet)
{
    uint32_t now[3];
    int i, any, ok, vie;
    if (!CM.put)
        return;
    CM.live = 0;
    vie = cap_vie();
    for (i = 0; i < 3; i++)
        now[i] = cap_buf_reg(i);
    ok = cap_buf_ours(now, CM.da, CM.lim, CM.cbm & CBM_CBW_MASK, CM.saved, &any);
    if (ok)
        cap_buf_write(now[0], CM.cbm, CM.saved);
    CM.put = 0;
    if (vie)
        CM.vie_ms = l1_now_ms();
    if (quiet)
        return;
    if (!ok)
        LOGE(TAG, "l1.cap.foreign: capture buffer registers at the hand-back (%s) are another writer's: CBM %08x CBOA "
                  "%08x CBLA %08x, all three kept (before us: %08x %08x %08x)",
             why, (unsigned)now[0], (unsigned)now[1], (unsigned)now[2], (unsigned)CM.saved[0], (unsigned)CM.saved[1],
             (unsigned)CM.saved[2]);
    else if (((now[0] ^ CM.cbm) & CBM_MASK & ~CBM_SBUF) && now[0] != (CM.saved[0] & CBM_MASK))
        LOGW(TAG, "capmode: CBM at the hand-back was %08x, not our %08x: another writer's bits kept, stride and mode put "
                  "back", (unsigned)now[0], (unsigned)CM.cbm);
    if (vie)
        LOGW(TAG, "capmode: the capture was running (VIE 1) at the hand-back (%s)", why);
}

/* Every way out of L1: both sets, read back, the file away. Before bind_back_locked(). */
static void cap_all_restore_locked(const char *why, int quiet)
{
    uint32_t want[3], sc[3];
    int put = CM.put, i, tries, bad = 0;
    long long t0;
    memcpy(sc, L1S.sc.saved, sizeof sc);
    memcpy(want, CM.saved, sizeof want);
    cap_restore_locked(why, quiet);
    scale_restore_locked(why, quiet);
    if (CM.dead)                         /* (a handler between two of its writes) */
        cap_scale_back();
    CM.sc_put = 0;
    if (!put)
        return;
    t0 = l1_now_ms();
    for (tries = 0;; tries++) {
        bad = (cap_buf_reg(0) != (want[0] & CBM_MASK)) | (cap_buf_reg(1) != (want[1] & CAP_ADDR_MASK)) << 1 |
              (cap_buf_reg(2) != (want[2] & CAP_ADDR_MASK)) << 2;
        for (i = 0; i < 3; i++)
            bad |= (sc_reg(i) != (sc[i] & k_sc_mask[i])) << (3 + i);
        if (!bad || quiet || tries >= 20 || l1_now_ms() - t0 >= 10)
            break;
#ifdef __QNXNTO__
        {
            struct timespec ts = {0, 1000000L};
            nanosleep(&ts, NULL);
        }
#endif
    }
    unlink(g_cap_file);
    if (quiet)
        return;
    if (bad)
        LOGE(TAG, "l1.cap.read_back: (%s) registers NOT as before CarPlay:%s%s%s%s%s%s", why, bad & 1 ? " CBM" : "",
             bad & 2 ? " CBOA" : "", bad & 4 ? " CBLA" : "", bad & 8 ? " CSC" : "", bad & 16 ? " CMSS" : "",
             bad & 32 ? " CMDS" : "");
    else
        LOGI(TAG, "capmode: all six capture registers put back and read back as before CarPlay (%s)", why);
    cap_state_log("after putting back");
}

/* CSC, CMSS, CMDS from before us, also halfway through scale_restore_locked(): if each holds ours, the old value or the
 * 1:1 in between, else none. */
static void cap_scale_back(void)
{
    int i;
    uint32_t v;
    if (!CM.sc_put)
        return;
    for (i = 0; i < 3; i++) {
        v = sc_reg(i);
        if (v != (CM.s.v[i] & k_sc_mask[i]) && v != (L1S.sc.saved[i] & k_sc_mask[i]) && !(i == 0 && v == CSC_ONE))
            return;
    }
    for (i = 2; i >= 0; i--)
        L1S.sc.cap[k_sc_reg[i]] = L1S.sc.saved[i];
}

/* In a signal handler, before the lock is tried: whoever holds it may never let go. Plain stores. */
static void cap_emergency(void)
{
    uint32_t now[3];
    int i, any;
    if (!CM.sel)
        return;
    CM.dead = 1;
    if (CM.put) {
        for (i = 0; i < 3; i++)
            now[i] = cap_buf_reg(i);
        if (cap_buf_ours(now, CM.da, CM.lim, CM.cbm & CBM_CBW_MASK, CM.saved, &any))
            cap_buf_write(now[0], CM.cbm, CM.saved);
    }
    cap_scale_back();
}

/* After each write of ours: 1 if a signal handler has put the registers back meanwhile. Then this write is undone. */
static int cap_dead_undo(void)
{
    if (!CM.dead)
        return 0;
    if (CM.put)
        cap_buf_write(CM.cbm, CM.cbm, CM.saved);
    cap_scale_back();
    return 1;
}

/* A process of ours was killed with its registers in place (CPL_L1CAP_SAVE is there): they go back if they are still the
 * ones it wrote. Anything else in them, or a file that is not whole or not from this start of the CIC: nothing is written. */
static void cap_repair_locked(const char *when)
{
    struct cap_file f;
    uint32_t now[6], up = (uint32_t)(l1_now_ms() / 1000);
    volatile uint32_t *c;
    int fd, i, any, sc_ok = 1, sc_any = 0, sc_did = 0, buf_ok, buf_did = 0;
    ssize_t n;
    if (CM.put || access(g_cap_file, F_OK) != 0)
        return;
    memset(&f, 0, sizeof f);
    fd = open(g_cap_file, O_RDONLY);
    n = fd >= 0 ? read(fd, &f, sizeof f) : -1;
    if (fd >= 0)
        close(fd);
    if (n != (ssize_t)sizeof f || f.magic != CAP_FILE_MAGIC || f.len != sizeof f || f.sum != cap_sum(&f) ||
        f.up_s > up) {
        LOGW(TAG, "l1.cap.repair: %s: %s is not a whole record of this start of the CIC (%d bytes, written at %u s, now "
                  "%u s): ignored, nothing written", when, g_cap_file, (int)n, (unsigned)f.up_s, (unsigned)up);
        unlink(g_cap_file);
        return;
    }
    if (!L1S.sc.cap)
        L1S.sc.cap = cap_map(1);
    if (!L1S.sc.cap) {
        LOGE(TAG, "l1.cap.repair: %s: no access to the capture registers: tried again at the next start", when);
        return;
    }
    c = L1S.sc.cap;
    for (i = 0; i < 3; i++) {
        now[i] = cap_buf_reg(i);
        now[3 + i] = sc_reg(i);
    }
    buf_ok = cap_buf_ours(now, f.da, f.lim, f.cbm[0] & CBM_CBW_MASK, f.saved, &any);
    if (buf_ok && any) {
        cap_buf_write(now[0], f.cbm[0], f.saved);
        buf_did = 1;
    }
    for (i = 0; i < 3; i++) {
        sc_any |= now[3 + i] == (f.sc[i] & k_sc_mask[i]) && now[3 + i] != (f.saved[3 + i] & k_sc_mask[i]);
        sc_ok &= now[3 + i] == (f.sc[i] & k_sc_mask[i]) || now[3 + i] == (f.saved[3 + i] & k_sc_mask[i]);
    }
    if (sc_ok && sc_any) {
        for (i = 2; i >= 0; i--)
            c[k_sc_reg[i]] = f.saved[3 + i];
        sc_did = 1;
    }
    LOGW(TAG, "l1.cap.repair: %s: CarPlay was killed at the earliest %u s ago with the capture registers in use. Found CBM "
              "%08x CBOA %08x CBLA %08x (%s), CSC %08x CMSS %08x CMDS %08x (%s); now %08x %08x %08x %08x %08x %08x",
         when, (unsigned)(up - f.up_s), (unsigned)now[0], (unsigned)now[1], (unsigned)now[2],
         buf_did ? "ours: put back" : buf_ok ? "as before CarPlay: left" : "another writer's: left", (unsigned)now[3],
         (unsigned)now[4], (unsigned)now[5], sc_did ? "ours: put back" : sc_ok ? "as before CarPlay: left"
                                                                              : "another writer's: left",
         (unsigned)c[CAPR_CBM], (unsigned)c[CAPR_CBOA], (unsigned)c[CAPR_CBLA], (unsigned)c[CAPR_CSC],
         (unsigned)c[CAPR_CMSS], (unsigned)c[CAPR_CMDS]);
    unlink(g_cap_file);
}

/* ---------------- run ---------------- */
/* CBOA = CBLA = da (in the ring CBLA = its last but one row). */
static void cap_point_locked(uint32_t da)
{
    volatile uint32_t *c = L1S.sc.cap;
    if (CM.dead)
        return;
    if (da > CM.cur) {                   /* CBLA never below CBOA in the ring */
        c[CAPR_CBLA] = da + (CM.cbm & CBM_SBUF ? 0u : CM.lim);
        c[CAPR_CBOA] = da;
    } else {
        c[CAPR_CBOA] = da;
        c[CAPR_CBLA] = da + (CM.cbm & CBM_SBUF ? 0u : CM.lim);
    }
    CM.cur = da;
    cap_dead_undo();
}

/* After DCM2 = 3: until CBDA0 is want and a vsync has applied L1's registers. 1 so; 0 not within limit_ms, or VIE came on
 * (CM.vie), or another thread wants L1, or L1 is off or not set up as ours (CM.gone: at once if applied). *v: CBDA0 last
 * read, *ms: when it first was want. */
static int cap_wait_locked(uint32_t want, unsigned limit_ms, uint32_t *v, double *ms)
{
    volatile uint32_t *r = L1S.regs;
    double t0 = l1_now_msf(), t = 0;
    int seen = 0, ruf, gone, ngone = 0;
    uint32_t m;
    *ms = -1;
    CM.gone = 0;
    for (;;) {
        ruf = (r[L1R_DCM2] & 2u) != 0;   /* before CBDA0: what is read after a clear RUF is the new frame's */
        *v = r[L1R_L1DA] & CAP_ADDR_MASK;
        m = r[L1R_L1M];
        /* (L1CS alone missing is the chip's answer, not another writer) */
        gone = !(r[L1R_DCM1] & L1_DCM1_L1E) || ((m ^ L1M_OURS) & ~L1M_CS);
        t = l1_now_msf() - t0;
        if (cap_vie()) {
            CM.vie = 1;
            return 0;
        }
        ngone = gone && !ruf ? ngone + 1 : 0;
        if (*v == want && (m & L1M_CS) && !gone) {
            if (!seen) {
                seen = 1;
                *ms = t;
                CM.early += ruf;
            }
            if (!ruf)
                return 1;
        } else {
            seen = 0;
        }
        if (ngone >= 2 || t >= limit_ms || g_l1_hurry || CM.dead) {
            CM.gone = gone;
            return 0;
        }
#ifdef __QNXNTO__
        {
            struct timespec ts = {0, 1000000L};
            nanosleep(&ts, NULL);
        }
#else
        if (l1_test_ruf_hook)
            l1_test_ruf_hook();
        else
            usleep(200);
#endif
    }
}

/* L1's registers for the normal or the capture mode, as CM.live says. */
static void cap_l1_write_locked(void)
{
    volatile uint32_t *r = L1S.regs;
    uint32_t wp, ws;
    window_get_locked(&wp, &ws);
    r[L1R_L1DA] = r[L1R_L1DA2] = cap_da();
    r[L1R_L1M] = cap_l1m();
    r[L1R_L1WP] = wp;
    r[L1R_L1WS] = ws;
    r[L1R_L1EM] = CM.live ? L1EM_VMAG_ON : 0u;
    r[L1R_DCM2] = 3u;
}

/* Out of capture mode, L1 kept: the small picture, then (applied) the capture's registers back. While the applied L1CS
 * is 1, L1DA is the read-only CBDA0 and the first write of it probably lost: written again after that. L1S.ruf_late:
 * that is not applied yet (no vsync, or cut short for a thread that hands L1 back). */
static void cap_exit_locked(const char *why)
{
    volatile uint32_t *r = L1S.regs;
    double t0;
    CM.live = 0;
    L1S.sc.want = 0;
    cap_l1_write_locked();
    ruf_wait_locked();
    cap_all_restore_locked(why, 0);
    if (L1S.ruf_late)
        return;                          /* the next flip or timer tick writes it */
    L1S.ruf_late = 1;
    if (g_l1_hurry || CM.dead)
        return;
    r[L1R_L1DA] = r[L1R_L1DA2] = cap_da();
    r[L1R_DCM2] = 3u;
    t0 = l1_now_msf();
    while ((r[L1R_DCM2] & 2u) && !g_l1_hurry && l1_now_msf() - t0 < CAP_AGAIN_MS) {
#ifdef __QNXNTO__
        struct timespec ts = {0, 1000000L};
        nanosleep(&ts, NULL);
#else
        if (l1_test_ruf_hook)
            l1_test_ruf_hook();
        else
            usleep(200);
#endif
    }
    L1S.ruf_late = (r[L1R_DCM2] & 2u) != 0;
}

/* After a wait that failed: 1 if that is because L1 was taken away, so the step is not to blame. */
static int cap_taken_locked(const char *when)
{
    volatile uint32_t *r = L1S.regs;
    if (!CM.gone)
        return 0;
    CM.taken++;
    if (CM.taken <= CAP_TAKEN_MAX + 1)
        LOGW(TAG, "capmode: step %s: L1 was taken away during the %s (DCM1 0x%08x L1M 0x%08x, ours 0x%08x), %d in a "
                  "row: %s", k_cms[CM.step], when, (unsigned)r[L1R_DCM1], (unsigned)r[L1R_L1M], (unsigned)L1M_OURS,
             CM.taken,
             CM.taken <= CAP_TAKEN_MAX ? "not counted, tried again" : "counted as failed from here on");
    return CM.taken <= CAP_TAKEN_MAX;
}

/* The next step after a failed one. why has CBDA0's reading. */
static void cap_next_locked(const char *why)
{
    int was = CM.step;
    CM.step++;
    CM.fails = CM.taken = CM.slow_told = 0;
    CM.flips = 0;
    CM.lat_sum = CM.lat_min = CM.lat_max = 0;
    CM.lat_n = CM.sum_n = 0;
    if (CM.step == CMS_SINGLE) {
        if (CM.frozen >= 0)
            CM.want_single = CM.frozen;
        else
            CM.step = CMS_SMALL;
    }
    if (CM.step == CMS_SMALL)
        CM.want_single = -1;
    LOGW(TAG, "capmode: step %s FAILED: %s; next: %s", k_cms[was], why, k_cms[CM.step]);
    if (CM.step == CMS_SMALL)
        LOGW(TAG, "capmode: RESULT: small picture (no step showed our surface), until CarPlay is opened again");
}

/* BMW uses the capture unit: L1 goes back now, without waiting for its list. As the hook does it for that list. */
static void cap_bmw_locked(const char *why)
{
    LOGW(TAG, "capmode: %s while L1 is ours: handed back at once, no stretching until CarPlay is opened again", why);
    cap_state_log("then");
    CM.step = CMS_SMALL;
    CM.want_single = -1;
    CM.vie = 0;
    L1S.blocked = 1;
    L1S.last28_ms = l1_now_ms();
    L1S.want = 0;
    L1S.blocks++;
    if (L1S.autost == AUTO_SHOWN || L1S.autost == AUTO_HELD)
        auto_back_locked(why, 1);        /* the HMI's list too, not only the capture */
    else
        handback_locked(why);
}

/* The five values a flip leaves and the scale read as we wrote them. */
static int cap_reads_ours(void)
{
    return cap_buf_reg(0) == (CM.cbm & CBM_MASK) && cap_buf_reg(1) == CM.cur &&
           cap_buf_reg(2) == CM.cur + (CM.cbm & CBM_SBUF ? 0u : CM.lim) && sc_is(L1S.sc.ours);
}

/* While capture mode is on: is the unit still ours? 0 yes; 1 no: L1 is handed back; 2: back to the small picture. */
static int cap_watch_locked(void)
{
    uint32_t now[3], sc[3];
    int i, any;
    if (!CM.live)
        return 0;
    if (cap_vie()) {
        cap_bmw_locked("the capture was switched on (VIE 1)");
        return 1;
    }
    if (CM.dead || CM.lost) {
        CM.step = CMS_SMALL;
        CM.want_single = -1;
        LOGW(TAG, "capmode: %s: small picture from here on", CM.dead ? "a fatal signal has put the registers back"
                                                                     : "the scale registers were given up");
        cap_exit_locked("given up");
        return 2;
    }
    if (cap_reads_ours()) {
        CM.odd_ms = 0;
        L1S.sc.seen = 1;
        return 0;
    }
    for (i = 0; i < 3; i++)
        now[i] = cap_buf_reg(i);
    if (!CM.odd_ms)
        CM.odd_ms = l1_now_ms();
    if (cap_buf_ours(now, CM.da, CM.lim, CM.cbm & CBM_CBW_MASK, CM.saved, &any) &&
        (now[0] == (CM.cbm & CBM_MASK) || now[0] == (CM.saved[0] & CBM_MASK)) && !sc_foreign(sc, 0) &&
        l1_now_ms() - CM.odd_ms < CAP_LAG_MS)
        return 0;                        /* a write of ours that does not read back yet */
    cap_bmw_locked("another program wrote the capture's registers");
    return 1;
}

/* One try at the current step: 1 the display shows the front surface from the capture buffer; 0 not (small picture). */
static int cap_enter_locked(void)
{
    volatile uint32_t *r = L1S.regs, *c = L1S.sc.cap;
    uint32_t stride = cap_stride(), len = L1S.s[0].info.stride * (uint32_t)L1_H, cie, rows, v = 0, vcm, da;
    const char *no = NULL;
    char why[160];
    int i, ok, same;
    double ms;
    CM.lost = CM.vie = 0;
    CM.odd_ms = 0;
    if (!(cap_cken() & CTL_CKEN_CAP0))
        no = "the capture unit has no clock";
    else if ((vcm = c[CAPR_VCM]) & VCM_VIE)
        no = "the capture is running (VIE 1)";
    else if (vcm & VCM_NRGB)
        no = "the capture is set to native RGB";
    else if (c[CAPR_CBM] & CBM_SBUF)
        no = "the capture is in single buffer mode already: someone else's";
    else if ((c[CAPR_CBM] & CBM_CBW_MASK) == stride / 64u << 16)
        no = "the capture's stride is the same as ours: could not be told apart";
    else if (CM.dead)
        no = "a fatal signal was seen";
    else {
        /* a capture that starts now: does its frame end inside our surface? */
        cie = c[CAPR_CIEND];
        rows = ((cie >> 16) & 0xfffu) + 1u;
        if (rows < L1_CAP_LINES)
            rows = L1_CAP_LINES;
        if (rows * stride > len || ((cie & 0xfffu) + 1u) * 2u > stride)
            no = "a capture starting now would write past our surface";
        for (i = 0; i < L1_NSURF; i++)
            if (!L1S.da[i] || (L1S.da[i] & ~CAP_ADDR_MASK) || L1S.s[i].info.stride * (uint32_t)L1_H < len)
                no = "a surface address that CBOA cannot hold";
    }
    if (no) {
        cap_state_log("not started");
        CM.step = CMS_SMALL;
        CM.want_single = -1;
        LOGW(TAG, "capmode: RESULT: not started: %s; small picture until CarPlay is opened again", no);
        return 0;
    }
    if (CM.told < 6)
        cap_state_log("before");
    CM.saved[0] = c[CAPR_CBM];
    CM.saved[1] = c[CAPR_CBOA];
    CM.saved[2] = c[CAPR_CBLA];
    memcpy(CM.da, L1S.da, sizeof CM.da);
    CM.mark = CM.da[0] + 64u;
    CM.lim = (len / stride - 2u) * stride;
    CM.cbm = (stride / 64u << 16) | 1u | (CM.step == CMS_RING ? 0u : CBM_SBUF);
    da = CM.da[CM.step == CMS_SINGLE ? CM.want_single : L1S.front];
    if (cap_file_write() != 0) {
        CM.step = CMS_SMALL;
        CM.want_single = -1;
        LOGE(TAG, "l1.cap.file: %s not written (errno %d): not started, nothing could put the registers back after a "
                  "kill; small picture", g_cap_file, errno);
        return 0;
    }
    /* the stride and single buffer mode first (BMW's address with it stays in BMW's ring), then the address, then the
     * ring if that is the step */
    CM.put = 1;
    CM.cur = 0;
    if (!CM.dead)
        c[CAPR_CBM] = CM.cbm | CBM_SBUF;
    cap_point_locked(da);
    if (!(CM.cbm & CBM_SBUF) && !CM.dead)
        c[CAPR_CBM] = CM.cbm;
    L1S.sc.w = CM.w;
    L1S.sc.h = CM.h;
    L1S.sc.s = CM.s;
    L1S.sc.want = 1;
    for (i = 0; i < 3; i++)
        L1S.sc.saved[i] = sc_reg(i);     /* (as scale_put_locked does: valid before sc_put says so) */
    CM.sc_put = 1;
    if (!CM.dead)
        scale_put_locked();              /* CMDS, CMSS, CSC, their old values in L1S.sc.saved */
    L1S.sc.log = 0;
    cap_dead_undo();
    CM.live = 1;
    cap_l1_write_locked();
    ok = cap_wait_locked(da, CAP_ENTER_MS, &v, &ms);
    if (CM.vie) {
        cap_bmw_locked("the capture was switched on (VIE 1)");
        return 0;
    }
    same = cap_reads_ours();
    if (CM.told++ < 6)
        cap_state_log(ok ? "started" : "tried");
    LOGI(TAG, "capmode: step %s, picture %ux%u, stride %u: CBOA 0x%08x written, CBDA0 0x%08x (%s) %.1f ms after; L1DA was "
              "set to 0x%08x", k_cms[CM.step], CM.w, CM.h, (unsigned)stride, (unsigned)da, (unsigned)v, cap_what(v, da),
         ms, (unsigned)CM.mark);
    if (ok && same) {
        CM.fails = 0;
        CM.sum_ms = l1_now_ms();
        if (CM.step == CMS_SINGLE)
            LOGI(TAG, "capmode: RESULT: CBDA0 frozen, all pictures go to surface %d (tearing possible). Full screen: the "
                      "scaler works, flips need the capture's vsync. Small or cropped: L1CS and VMAG are not enough",
                 CM.want_single);
        return 1;
    }
    i = g_l1_hurry && !CM.dead;
    if (!ok && !i && !CM.dead && cap_taken_locked("start")) {
        cap_exit_locked("L1 was taken away");
        L1S.ruf_late = 1;                /* flipped again, which takes L1 back first; then this step again */
        return 0;
    }
    if (!(r[L1R_L1M] & L1M_CS))
        snprintf(why, sizeof why, "L1CS did not stick (L1M 0x%08x)", (unsigned)r[L1R_L1M]);
    else if (!same)
        snprintf(why, sizeof why, "the capture registers do not read back as written (CBM 0x%08x, wrote 0x%08x)",
                 (unsigned)c[CAPR_CBM], (unsigned)CM.cbm);
    else
        snprintf(why, sizeof why, "CBDA0 0x%08x, wanted 0x%08x: %s", (unsigned)v, (unsigned)da, cap_what(v, da));
    if (CM.cbm & CBM_SBUF)
        CM.frozen = (r[L1R_L1M] & L1M_CS) ? cap_ours_addr(v) : -1;
    cap_exit_locked("step failed");
    if (!i)
        cap_next_locked(why);            /* (cut short for another thread: the same step again later) */
    return 0;
}

/* After a flip or a timer tick with L1 ours: the next try, if one is due. At most one per call: the lock is free in
 * between. */
static void cap_step_locked(void)
{
    if (!CM.sel || !CM.elig || CM.live || CM.step >= CMS_SMALL || !L1S.asserting || !L1S.regflip || L1S.ruf_late ||
        L1S.nopic || g_l1_hurry || !l1_ours_locked())
        return;
    if (CM.step == CMS_SINGLE && CM.single != CM.want_single)
        return;                          /* not before the DSP writes there (rgb_route.c, l1_layout) */
    cap_enter_locked();
}

/* The display takes each new address one vsync late: said once per step, and in each summary. */
static int cap_slow_locked(void)
{
    double avg = CM.lat_n >= CAP_LOG_FLIPS ? CM.lat_sum / (double)CM.lat_n : 0.0;
    if (avg <= CAP_SLOW_MS)
        return 0;
    if (!CM.slow_told) {
        CM.slow_told = 1;
        LOGW(TAG, "capmode: RESULT: works but one vsync late, frame rate halves (step %s, CBOA to CBDA0 %.1f ms on "
                  "average over %lu flips)", k_cms[CM.step], avg, CM.lat_n);
    }
    return 1;
}

static void cap_sum_log(const char *when)
{
    long long now = l1_now_ms();
    double s = (double)(now - CM.sum_ms) / 1000.0;
    uint32_t vccc = 0;
    if (!CM.live)
        return;
    cap_vccc(&vccc);
    LOGI(TAG, "capmode: %s: step %s, %lu flips followed, %lu not, %.1f per s; CBOA to CBDA0 min %.1f avg %.1f max %.1f ms, "
              "%lu before the vsync; CBOA %08x CBDA0 %08x%s, CBM %08x VCM %08x VCCC %08x, drift %lu%s",
         when, k_cms[CM.step], CM.flips, CM.bad, s > 0 ? (double)CM.sum_n / s : 0.0, CM.lat_min,
         CM.lat_n ? CM.lat_sum / (double)CM.lat_n : 0.0, CM.lat_max, CM.early, (unsigned)L1S.sc.cap[CAPR_CBOA],
         (unsigned)L1S.regs[L1R_L1DA], (L1S.regs[L1R_L1DA] & CAP_ADDR_MASK) == CM.cur ? "" : " NOT THE SAME",
         (unsigned)L1S.sc.cap[CAPR_CBM], (unsigned)L1S.sc.cap[CAPR_VCM], (unsigned)vccc, CM.drift,
         cap_slow_locked() ? "; works but one vsync late, frame rate halves" : "");
    CM.lat_sum = CM.lat_min = CM.lat_max = 0;
    CM.lat_n = CM.sum_n = 0;
    CM.sum_ms = now;
}

/* keep_locked() in capture mode. As there: 0, or gf_layer_update's rc; L1S.ruf_late: not acked, flipped again. */
static int cap_keep_locked(int why)
{
    volatile uint32_t *r = L1S.regs;
    uint32_t da, before, v = 0;
    double ms = 0;
    char text[160];
    int rc, ok = 0, still = 0;           /* still: one surface for all pictures, and the display reads it */
    if ((rc = cap_watch_locked()) != 0)
        return rc == 1 ? 0 : keep_locked(why);
    da = CM.step == CMS_SINGLE ? CM.da[CM.want_single] : CM.da[L1S.front];
    before = r[L1R_L1DA] & CAP_ADDR_MASK;
    L1S.last_assert_ms = l1_now_ms();
    if (l1_ours_locked()) {
        if (why != A_FLIP) {
            regs_put_locked(why);
            if ((r[L1R_L1DA] & CAP_ADDR_MASK) != CM.cur)
                CM.drift++;
            return 0;
        }
        L1S.rflips++;
        still = CM.step == CMS_SINGLE && before == da;
        if (!still) {
            if (da != CM.cur)
                cap_point_locked(da);
            r[L1R_DCM2] = 3u;
        }
    } else {
        L1S.rflip_gf++;                  /* a list or a root change took L1: through the driver, then ours again */
        if (da != CM.cur)
            cap_point_locked(da);
        rc = assert_locked(why);
        if (rc != 0 || why != A_FLIP)
            return rc;
    }
    if (still) {
        ok = 1;
        v = before;
    } else {
        ok = cap_wait_locked(da, CAP_FLIP_MS, &v, &ms);
    }
    L1S.last_assert_ms = l1_now_ms();
    if (CM.vie) {
        cap_bmw_locked("the capture was switched on (VIE 1)");
        return 0;
    }
    if (ok) {
        CM.fails = CM.taken = 0;
        CM.flips++;
        CM.sum_n++;
        if (!still) {
            CM.lat_sum += ms;
            if (!CM.lat_n || ms < CM.lat_min)
                CM.lat_min = ms;
            if (ms > CM.lat_max)
                CM.lat_max = ms;
            CM.lat_n++;
        }
        if (CM.flips <= CAP_LOG_FLIPS)
            LOGI(TAG, "capmode: flip %lu: CBOA 0x%08x, CBDA0 0x%08x -> 0x%08x after %.1f ms", CM.flips, (unsigned)da,
                 (unsigned)before, (unsigned)v, ms);
        if (CM.flips == CAP_PROVEN && CM.step != CMS_SINGLE)
            LOGI(TAG, "capmode: RESULT: CBDA0 follows CBOA with the capture off (step %s). Full screen: it works. Small or "
                      "cropped: L1CS and VMAG are not enough, the scaler probably needs VIE 1", k_cms[CM.step]);
        if (CM.flips == CAP_LOG_FLIPS)
            cap_slow_locked();
        if (CM.flips % CAP_SUM_FLIPS == 0)
            cap_sum_log("running");
        L1S.ruf_late = 0;
        return 0;
    }
    L1S.ruf_late = 1;                    /* not acked: the DSP keeps off the surface that may still be shown */
    if (g_l1_hurry || CM.dead || cap_taken_locked("flip"))
        return 0;
    CM.bad++;
    CM.fails++;
    snprintf(text, sizeof text, "flip: CBDA0 0x%08x (before 0x%08x), wanted 0x%08x: %s", (unsigned)v, (unsigned)before,
             (unsigned)da, cap_what(v, da));
    if (CM.bad_logged++ < 20)
        LOGW(TAG, "capmode: flip %lu not followed within %d ms: %s", CM.flips + 1, CAP_FLIP_MS, text);
    if (CM.fails < (CM.flips >= CAP_PROVEN ? CAP_FLIP_FAILS : 1))
        return 0;
    if (CM.cbm & CBM_SBUF)
        CM.frozen = cap_ours_addr(v);
    cap_exit_locked("flip not followed");   /* the front picture small: applied, so it may be acked (ruf_late as it says) */
    cap_next_locked(text);
    return 0;
}

/* scale_for_picture_locked() of this mode: the front picture's size and values. */
static void cap_for_picture_locked(unsigned w, int from_dsp)
{
    uint32_t wh = L1S.sps_wh;
    unsigned sw = (wh >> 16) & ~1u, sh = (wh & 0xffffu) & ~1u;
    struct l1_scale s;
    int elig = !L1S.mirror && w && sw && !(from_dsp && w != sw) && l1_scale_calc(sw, sh, L1_W, L1_H, &s) == 0 &&
               l1_cap_stride(sw) == cap_stride();
    if (elig && CM.elig && CM.w == sw && CM.h == sh)
        return;
    if (CM.live)
        cap_exit_locked("another picture size");
    CM.elig = elig;
    if (elig) {
        CM.w = sw;
        CM.h = sh;
        CM.s = s;
    }
}

/* Before a flip: the surfaces' layout the DSP writes since the last configuration (l1_layout). */
static void cap_layout_locked(void)
{
    if (CM.stride == CM.stride_next && CM.single == CM.single_next)
        return;
    if (CM.live)
        cap_exit_locked("another layout of the surfaces");
    CM.stride = CM.stride_next;
    CM.single = CM.single_next;
    CM.elig = 0;                         /* looked at again with this picture */
}

/* While HmiMain shows the camera or a video: its own values, read only, about once a second. For the way that would
 * let the capture run (what VCM, VCCC and the buffer look like then). */
static void cap_sample_locked(long long now)
{
    static const unsigned char reg[8] = {CAPR_VCM, CAPR_CSC, CAPR_CBM, CAPR_CBOA, CAPR_CIEND, CAPR_CMSS, CAPR_CMDS,
                                         CAPR_CISTR};
    uint32_t v[12];
    int i;
    if (!L1S.last_list_28) {
        CM.sampled = 0;
        return;
    }
    if (!CM.sel || !L1S.sc.cap || !L1S.regs || L1S.asserting || L1S.unbound || CM.put || now - CM.sample_ms < 1000 ||
        CM.samples >= 40 || !(cap_cken() & CTL_CKEN_CAP0))
        return;
    CM.sample_ms = now;
    for (i = 0; i < 8; i++)
        v[i] = L1S.sc.cap[reg[i]];
    v[8] = L1S.regs[L1R_L1M];
    v[9] = L1S.regs[L1R_L1EM];
    v[10] = L1S.regs[L1R_L1WS];
    v[11] = L1S.regs[L1R_L1DA];          /* CBDA0: moves by itself, no change of the set-up */
    if (CM.sampled >= 4 && memcmp(v, CM.sample, 11 * sizeof v[0]) == 0)
        return;
    memcpy(CM.sample, v, sizeof v);
    CM.sampled++;
    CM.samples++;
    cap_state_log("BMW's camera / video (read only)");
}

static void cap_setup_locked(int sel)
{
    CM.sel = 0;
    CM.step = CMS_SBUF;
    CM.elig = CM.lost = CM.fails = CM.told = CM.gone = CM.taken = CM.slow_told = 0;
    CM.frozen = CM.want_single = CM.single = CM.single_next = -1;
    CM.stride = CM.stride_next = 0;
    CM.flips = CM.bad = CM.bad_logged = CM.early = CM.drift = CM.lat_n = CM.sum_n = 0;
    CM.lat_sum = CM.lat_min = CM.lat_max = 0;
    CM.samples = CM.sampled = 0;
    if (!sel)
        return;
    cap_maps();
    if (CM.dead) {
        LOGW(TAG, "capmode: off: a fatal signal was seen in this process");
        return;
    }
    CM.sel = 1;
    LOGI(TAG, "capmode: EXPERIMENT (" CPL_L1SCALE_ON ": 2): a CarPlay picture smaller than %dx%d is shown through L1's "
              "capture mode, enlarged by Carmine's scaler, the capture itself off", L1_W, L1_H);
    cap_state_log("at the set-up");
    LOGI(TAG, "capmode: CHP 0x%x: the capture unit is set to %u px a line (at most 840; not changed by CarPlay): a "
              "wider picture may be cut or fail", (unsigned)(L1S.sc.cap[CAPR_CHP] & 0x1ffu),
         (unsigned)(L1S.sc.cap[CAPR_CHP] & 0x1ffu) * 2u);
}
