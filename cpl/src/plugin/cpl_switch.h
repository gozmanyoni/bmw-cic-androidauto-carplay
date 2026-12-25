/* Switching to another phone (or connecting the same one again) in one press: the running session ends as with
 * Disconnect, everything of it closes, then Connect with that phone alone called. Only the order of things and their time
 * limits, no calls of its own: cpl_switch_hmi.h asks cpl_switch_tick() once a second. */
#ifndef CPL_SWITCH_H
#define CPL_SWITCH_H

enum { CPL_SW_IDLE, CPL_SW_CLOSING, CPL_SW_POSTED, CPL_SW_CALLING };
enum {
    CPL_SW_NONE,
    CPL_SW_POST,          /* everything is closed: Connect now, on the HMI thread (then cpl_switch_connected) */
    CPL_SW_DONE,          /* the phone is here */
    /* given up; the session that runs (if one does) is to end, except after CABLE, where it is the cabled iPhone's */
    CPL_SW_FAIL_CLOSING, CPL_SW_FAIL_HMI, CPL_SW_FAIL_CABLE, CPL_SW_FAIL_DONGLE, CPL_SW_FAIL_REACH,
    CPL_SW_FAIL_START     /* the new session ended by itself before the phone was here: it says why (cicplay_result) */
};
enum { CPL_SW_VIA_NONE, CPL_SW_VIA_CABLE, CPL_SW_VIA_WIFI };   /* cicplay_transport() */
#define CPL_SW_CLOSE_MS 40000L     /* the display's close may take its own 15 s timeouts */
#define CPL_SW_POST_MS 20000L      /* the HMI executor drops a job after 15 s */
#define CPL_SW_CALL_MS 60000L      /* the dongle's firmware (~10 s), then calls of ~5 s each */

/* wireless: a certain phone; 0: whatever is on the cable. again: the session was to come back as it was, not another phone's:
 * an iPhone put on the cable while it closed is taken then, as by any Connect, rather than leave no session at all. */
typedef struct { int st; long since; int wireless, again; } CplSwitch;
typedef struct {
    long now;
    int quiet;            /* no session, no display, no worker left */
    int cooled;           /* long enough since the last session for a phone on the cable to be back */
    int cable;            /* an iPhone is on USB */
    int session;          /* the session's poll thread runs */
    int via;              /* CPL_SW_VIA_* of that session */
    int here;             /* the phone asked for is connected */
} CplSwitchIn;

static void cpl_switch_begin(CplSwitch* s, int wireless, int again, long now) { s->st = CPL_SW_CLOSING; s->since = now; s->wireless = wireless; s->again = again; }
static void cpl_switch_connected(CplSwitch* s, long now) { s->st = s->wireless ? CPL_SW_CALLING : CPL_SW_IDLE; s->since = now; }
static int cpl_switch_tick(CplSwitch* s, const CplSwitchIn* in) {
    unsigned long age = (unsigned long)(in->now - s->since);
    int act = CPL_SW_NONE;
    switch (s->st) {
    case CPL_SW_CLOSING:
        if (in->quiet && s->wireless && in->cable && s->again) s->wireless = 0;
        if (in->quiet && s->wireless && in->cable) act = CPL_SW_FAIL_CABLE;
        else if (in->quiet && (s->wireless || in->cooled)) { s->st = CPL_SW_POSTED; s->since = in->now; return CPL_SW_POST; }
        else if (age > (unsigned long)CPL_SW_CLOSE_MS) act = CPL_SW_FAIL_CLOSING;
        break;
    case CPL_SW_POSTED:
        if (age > (unsigned long)CPL_SW_POST_MS) act = CPL_SW_FAIL_HMI;
        break;
    case CPL_SW_CALLING:
        if (in->here) act = CPL_SW_DONE;
        else if (in->session && in->via == CPL_SW_VIA_CABLE) act = in->cable ? CPL_SW_FAIL_CABLE : CPL_SW_FAIL_DONGLE;
        else if (!in->session) act = CPL_SW_FAIL_START;
        else if (age > (unsigned long)CPL_SW_CALL_MS) act = CPL_SW_FAIL_REACH;
        break;
    }
    if (act != CPL_SW_NONE) s->st = CPL_SW_IDLE;
    return act;
}
#endif
