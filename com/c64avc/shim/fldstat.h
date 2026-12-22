/*
 * fldstat: how often tvo changes the picture it displays (measuring build only, -DC64_STAGE_TIMING; clkpub.c's task
 * polls it about every 1 ms). Our own file (bmw-cic port). C89 + stdint, no I/O: the PC test compiles it as it is.
 *
 * A "change" is a new value of tvo's current-display record pointer or of the PTS in that record (+0x40), the
 * words clkpub.c already snapshots. The time between two changes (the sum of the poll intervals in between) goes
 * into one of FLD_NBINS bins by whole milliseconds (rounded): <= 14, 15-18, 19-22, 23-30, 31-36, 37-45, > 45. An
 * interval during which one poll came more than FLD_GAP_US after the one before (the task was held up) is not
 * binned but counted in u: a change may have been missed in it, and its end is late; so is the next interval when
 * the change was seen by such a poll. The first change after the start has no interval.
 */
#ifndef FLDSTAT_H
#define FLDSTAT_H

#include <stdint.h>
#include <string.h>

#define FLD_NBINS     7
#define FLD_GAP_US    3000u         /* a poll this long after the one before: the interval is not binned */
#define FLD_WINDOW_US 5000000u      /* one log line per 5 s */
#define FLD_SAT       0x40000000u   /* times saturate here (no wrap) */

typedef struct fldstat {
    uint32_t ptr, pts;              /* the last value seen */
    uint32_t since_change;          /* us since the last change */
    uint32_t since_win;             /* us since the window began */
    uint32_t n, u, polls, gap_max;  /* this window: changes, intervals not binned, polls, longest poll gap (us) */
    uint32_t b[FLD_NBINS];          /* this window: binned intervals */
    int have_key, have_change, unsure;
} fldstat_t;

static void fld_init(fldstat_t *f)
{
    memset(f, 0, sizeof(*f));
}

/* the bin of an interval of us microseconds */
static uint32_t fld_bin(uint32_t us)
{
    uint32_t ms = (us + 500u) / 1000u;
    if (ms <= 14u) return 0u;
    if (ms <= 18u) return 1u;
    if (ms <= 22u) return 2u;
    if (ms <= 30u) return 3u;
    if (ms <= 36u) return 4u;
    if (ms <= 45u) return 5u;
    return 6u;
}

static uint32_t fld_sat_add(uint32_t a, uint32_t b)
{
    return b >= FLD_SAT || a >= FLD_SAT - b ? FLD_SAT : a + b;
}

/* One poll: dt_us since the poll before (ignored on the first), the record pointer and its PTS read now. */
static void fld_poll(fldstat_t *f, uint32_t dt_us, uint32_t ptr, uint32_t pts)
{
    f->polls++;
    if (!f->have_key) {
        f->have_key = 1;
        f->ptr = ptr;
        f->pts = pts;
        return;
    }
    if (dt_us > f->gap_max)
        f->gap_max = dt_us;
    if (dt_us > FLD_GAP_US)
        f->unsure = 1;
    f->since_change = fld_sat_add(f->since_change, dt_us);
    f->since_win = fld_sat_add(f->since_win, dt_us);
    if (ptr == f->ptr && pts == f->pts)
        return;
    f->ptr = ptr;
    f->pts = pts;
    f->n++;
    if (f->have_change) {
        if (f->unsure)
            f->u++;
        else
            f->b[fld_bin(f->since_change)]++;
    }
    f->have_change = 1;
    /* seen after a long gap: the change's time is not known to FLD_GAP_US, so neither is the next interval's start */
    f->unsure = dt_us > FLD_GAP_US;
    f->since_change = 0;
}

static int fld_window_done(const fldstat_t *f)
{
    return f->since_win >= FLD_WINDOW_US;
}

/* a new window; the last value and the running interval are kept */
static void fld_window_reset(fldstat_t *f)
{
    f->since_win = 0;
    f->n = f->u = f->polls = f->gap_max = 0;
    memset(f->b, 0, sizeof(f->b));
}

#endif
