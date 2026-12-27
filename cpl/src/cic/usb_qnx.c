/*
 * struct cp_usb and struct cp_usb_ncm on the CIC: QNX 6.3.2's io-usb through
 * libusbdi (sys/usbdi.h, -lusbdi).
 *
 * How libusbdi is driven here follows libcicaa
 * (aa/src/libcicaa/aa_usb_qnx.c) and the QNX 6.3.0 SP3 USB
 * DDK reference (www.qnx.com/developers/docs/6.3.0SP3/ddk_en/usb/):
 *
 *  - One usbd_connect() per process (filter: Apple's vendor id), shared by the
 *    watcher and the open, counted. Its insertion/removal callbacks run on
 *    libusbdi's own thread and only update a table of attached iPhones.
 *  - usbd_attach() the reported instance, read every configuration
 *    (GET_DESCRIPTOR through usbd_descriptor(), parsed here; the descriptor
 *    tree of usbd_parse_descriptors() is the fallback), pick the highest one
 *    with usbmux + CDC NCM, usbd_select_config() it and reconnect (io-usb
 *    reports the new configuration's interfaces only to a new connection), then usbd_attach() each
 *    interface used (usbmux, NCM communication, NCM data: io-usb reports each
 *    as an instance of its own, and a pipe works only through its own
 *    interface's attachment) and usbd_select_interface() the NCM data
 *    interface's alternate setting with the bulk endpoints.
 *  - Control transfers (vendor 0x52, NCM class requests): usbd_setup_vendor +
 *    usbd_io() with no callback; the DDK says vendor requests are synchronous
 *    only.
 *  - Bulk transfers: usbd_io() with a completion callback and a condition
 *    variable. libcicaa found usbd_io() asynchronous on this io-usb (a bulk OUT
 *    came back "in progress"); a bulk IN stays submitted across read timeouts
 *    so a timeout never throws away data already on its way.
 *
 * Runs inside HmiMain: nothing here may crash it when the phone is pulled. A
 * transfer that does not end after an abort is left allocated (logged) rather
 * than freed under a callback that may still come.
 *
 * Off QNX the file compiles to stubs that fail with a log line, so libcicplay
 * builds on a host.
 */
#include "usb_qnx.h"

#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "cp_log.h"
#include "cpl_paths.h"
#include "net/cp_cycles.h"

#define TAG "usb-qnx"

#ifdef __QNX__

#ifdef CP_USBDI_H          /* a host test's stand-in for libusbdi */
#include CP_USBDI_H
#else
#include <sys/mman.h>
#include <sys/usbdi.h>
#include "usb_hangrec.h"
#include "usb_recover_qnx.h"
#endif

#define IS_PHONE(vid, pid) ((vid) == CP_USB_APPLE_VENDOR && ((pid) & 0xff00) == 0x1200)
/* What auto-open may start for: CarPlay-capable iPhones (0x12a8 = iPhone 5 and later,
 * 0x12ac = iPhone). The rest of 0x12xx (iPod, iPad, TV, Watch, DFU/recovery) is left to
 * the Connect button, which takes IS_PHONE. */
#define IS_IPHONE(vid, pid) ((vid) == CP_USB_APPLE_VENDOR && ((pid) == 0x12a8 || (pid) == 0x12ac))
#define MAX_INST 32
#define CTL_TIMEOUT_MS 2000
#define OUT_TIMEOUT_MS 5000
/* A write still out after this long, with nothing coming in either: is it the controller (cp_ehci_async_stuck)? Looked
 * at again every OUT_AGAIN_MS. In the cars' logs a write took 25 ms at most, while an idle phone may send nothing for
 * seconds: that alone says nothing. Up to OUT_SURE_MS only the whole picture of a hang counts. */
#define OUT_LOOK_MS 300
#define OUT_AGAIN_MS 250
#define OUT_STOOD_MS 1000                /* a round takes 0.4 s at most: over that this process stood still */
#define OUT_SURE_MS 2000
#define ABORT_WAIT_MS 1000
/* The controller has stopped and has taken up its work again (unstick; if it has not, nothing is waited for): how long
 * after it data has to move, the phone may be slow, how much longer the
 * other direction's first transfer is waited for (only for the log), the least time between two of them, and how many a
 * session gets. */
#define UNSTICK_MOVE_MS 2500
#define UNSTICK_BOTH_MS 200
#define UNSTICK_AGAIN_MS 5000
#define UNSTICK_MAX 6
/* A removal of the phone up to this long after it counts as the hang's (g_hung_gone). */
#define UNSTICK_REMOVED_MS 10000
/* A phone reported removed while a write had been out for this long and nothing had come in either: USB had hung before.
 * When a phone is unplugged the transfers end with an error at once: in the cars' logs the removal followed 5 to 61 ms
 * after that, and the last traffic was no more than about 0.2 s before it. */
#define STALL_MS 1000
#define STALL_ERR_MS 500                    /* the write's error may come that long before the removal is reported */
/* Removals of our own device are not taken as unplugging for this long after
 * a configuration change (io-usb may report the old interfaces as removed). */
#define RECONFIG_GRACE_MS 2000
#define CFG_BUF 4096
/* A control transfer io-usb gave up on took its 2 s or more; a request the phone refuses fails at once. */
#define DEAD_CTL_MS 1500
/* For the phone to come back after io-usb was restarted: the mode switch and a second enumeration. */
#define AFTER_RESTART_MS 25000
/* For io-usb to report the phone back after its port was switched off and on, and again from its removal on: a hung
 * io-usb reported that 6 s late once. No log shows it reporting the phone back after that: not known if it would. */
#define PORT_OFF_MS 1000
#define PORT_BACK_MS 7000
/* The second time. */
#define PORT_OFF_LONG_MS 3000
#define PORT_BACK_LONG_MS 12000
/* The quick recovery, from the controller's light reset on. In the cars the phone was reported removed 30 to 80 ms after it,
 * and listed again 1 to 2 s after that: still listed as it hung, or not back by then, the port's power goes off and on. */
#define QUICK_LEAVE_MS 700
#define QUICK_BACK_MS 3000
/* Then it changes to its CarPlay mode: gone 30 to 110 ms after the request, back 1.3 to 1.6 s after it. */
#define QUICK_MODE_MS 3000
#define QUICK_BUSY_MS 1000                  /* another client has it: the next open sees to it then */
#define QUICK_HOLD_MS 20000                 /* held for a next session no longer than this */
#define QUICK_TICK_MS 25
/* How long a write whose controller runs again after a light reset is watched: its phone does not answer any more. */
#define QUICK_MOVE_MS 400
/* After a hang and what follows it (closed_main) the port is watched this long, as long as the plugin tries to connect again
 * (CPL_USB_AGAIN_GIVE_UP_MS). Empty with its power on for WATCH_EMPTY_MS: the phone was unplugged. Not at once: with a
 * phone plugged in it has read empty right after the power came back, too. */
#define WATCH_MS 30000
#define WATCH_EMPTY_MS 2000
#define WATCH_TICK_MS 250
/* A Connect that comes later than this after a hang is no recovery any more: no "USB recovery" line. */
#define REC_LATE_MS 60000
#define REC_TEXT 480
/* For another io-usb client (the CIC's media launcher takes each Apple device as it comes) to let go of the phone:
 * attaching is tried again every 250 ms for this long before the open gives up. */
#define BUSY_FOR_MS 10000

static int64_t now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static void sleep_ms(int ms)
{
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

/* ---------------- the device as cp_usb and cp_usb_ncm share it ---------------- */

struct qdev {
    struct usbd_device *dev;
    usbd_device_instance_t inst;
    struct usbd_pipe *ctl;            /* default pipe */
    pthread_mutex_t ctl_lock;         /* one control transfer at a time */
    volatile int gone;                /* io-usb reported it removed */
    volatile int64_t reconfig_until;  /* see RECONFIG_GRACE_MS */
    int refs;                         /* under g_mx */
    int unsticks;                     /* under g_mx: unstick()'s attempts in this session */
    int64_t unstick_end;              /* and when the last one ended */
};

/* ---------------- the io-usb connection and the table it keeps ---------------- */

static pthread_mutex_t g_conn_lock = PTHREAD_MUTEX_INITIALIZER;  /* g_conn, g_refs */
static struct usbd_connection *g_conn;
static int g_refs;

static pthread_mutex_t g_mx = PTHREAD_MUTEX_INITIALIZER;  /* g_inst, g_ninst, g_open, qdev.refs */
static usbd_device_instance_t g_inst[MAX_INST];
static int g_ninst;
static struct qdev *g_open;          /* the device cp_usb_qnx_open attached, if any */

/* The USB link is dead: transfers in both directions hang and io-usb reports no removal even when the phone is
 * unplugged. Set by link_dead() and finish_open(), cleared when io-usb reports the phone removed or is restarted. */
static volatile int g_dead;
static usbd_device_instance_t g_dead_inst;  /* under g_mx: the phone it happened with */
static int g_down;                          /* io-usb was ended and not started again (the opening thread's own) */
static int g_open_hung;                     /* finish_open failed on it (the opening thread's own) */
static volatile int g_lost;                 /* the last open could not get USB going again: cp_usb_qnx_lost()'s value */
/* recover_usb() switched the port and the phone was not reported back since: the next open tries again, also when
 * io-usb has reported the removal (g_dead is 0 then). Cleared by a phone's insertion and by an open that works. */
static volatile int g_unrecovered;
static unsigned g_removals, g_inserts;      /* under g_mx: reported on g_dead_inst's bus */
static volatile uint32_t g_last_in;         /* ms of the last completed bulk IN, any pipe */
static volatile uint32_t g_last_out;        /* and bulk OUT */
/* The last bulk IN transfers of a pipe, for link_dead()'s log. Written by the pipe's reader alone; read without a lock:
 * at worst an entry is half new. */
#define IN_LOG 16
struct in_log {
    const char *name;
    volatile unsigned n;
    struct {
        uint32_t ms, len;
    } at[IN_LOG];
};
static struct in_log g_in_log[2] = {{"ncm in", 0, {{0, 0}}}, {"usbmux in", 0, {{0, 0}}}};
/* unstick(), all under g_mx: one is running, how many have ended, whether the last one helped. */
static int g_unstick_on, g_unstick_ok;
static unsigned g_unstick_n;
static int64_t g_unstick_at;                /* under g_mx: when the last attempt on the controller began, 0: none, or
                                             * its outcome is told */
/* The phone was reported removed at a hang or just after it: g_dead is 0 then, yet the session ended by the hang, not
 * by somebody's hand. Until the next open or watch_step(). */
static volatile int g_hung_gone;
static unsigned g_watch_id;                 /* under g_mx: closed_main()'s last thread */
static void (*g_restart_hook)(int up);
/* cp_usb_qnx_closed()'s switching of the port, under g_mx: EARLY_RUNS while the power is off, then EARLY_ON, since
 * g_early_on, until the phone is listed again or an open has looked. What on_remove() and on_insert() had counted before
 * the power went off and before it came on. */
enum { EARLY_NONE, EARLY_RUNS, EARLY_ON };
static volatile int g_early;
static int64_t g_early_on;
static unsigned g_early_removals, g_early_inserts;
/* The quick recovery, under g_mx: QUICK_RESET from the light reset on, within the session; QUICK_RUNS while its thread waits
 * for the phone, QUICK_HOLDS while it has it for the next open. QUICK_FAILED: the reset did not get the controller going. */
enum { QUICK_NONE, QUICK_RESET, QUICK_RUNS, QUICK_HOLDS, QUICK_FAILED };
static volatile int g_quick;
static int g_quick_use = 1;                 /* 0: CPL_QUICKREC_OFF exists, looked at by each open */
static volatile int g_quick_want;           /* an open waits for it */
static int64_t g_quick_at;                  /* the reset */
static unsigned g_quick_removals;           /* g_removals before it */
static volatile unsigned g_changes;         /* on_insert() and on_remove() calls: has io-usb's list changed? */
static pthread_mutex_t g_rec_lock = PTHREAD_MUTEX_INITIALIZER;
static struct usb_rec g_rec;                /* the recovery going on, for its log line */
/* For the session's summary (cp_usb_qnx_counts), from its open on. */
static volatile unsigned g_outs[2];         /* completed bulk OUT: NCM, usbmux (each by one writer at a time) */
static int64_t g_out_since[2];              /* under g_mx: since when a write is out, as g_outs; 0: none */
static int64_t g_stalled_at;                /* under g_mx: when a write that had been out for STALL_MS ended with an error */
static unsigned g_hangs, g_moved;           /* under g_mx: hangs, and those that ended with data moving again */
static volatile uint32_t g_in_bytes[2], g_out_bytes[2];   /* NCM, usbmux; each by one thread at a time */

static pthread_mutex_t g_cb_lock = PTHREAD_MUTEX_INITIALIZER;   /* held while arrived runs */
static void (*g_arrived)(void *user);
static void *g_arrived_user;
static pthread_mutex_t g_watch_lock = PTHREAD_MUTEX_INITIALIZER;
static int g_watching;

static pthread_mutex_t g_str_lock = PTHREAD_MUTEX_INITIALIZER;  /* usbd_string's static buffer */

static int same_dev(const usbd_device_instance_t *a, const usbd_device_instance_t *b)
{
    return a->path == b->path && a->devno == b->devno && a->generation == b->generation;
}

/* Under g_mx: the quick recovery is under way, or has the phone. */
static int quick_on(void)
{
    return g_quick == QUICK_RESET || g_quick == QUICK_RUNS || g_quick == QUICK_HOLDS;
}

/* Under g_mx: our own switching of the port, or the quick recovery, has taken the phone away and it is not back yet. */
static int early_away(void)
{
    return quick_on() || g_early == EARLY_RUNS || (g_early == EARLY_ON && now_ms() - g_early_on < PORT_BACK_MS);
}

/* USB has hung: the recovery's log line begins. noticed: when, 0: now. Not under g_mx. */
static void rec_start(int64_t noticed)
{
    char text[REC_TEXT] = "";
    int64_t now = now_ms(), data = now - (int64_t)((uint32_t)now - g_last_in);
    pthread_mutex_lock(&g_rec_lock);
    if (g_rec.at[USB_REC_DATA])
        usb_rec_text(&g_rec, text, sizeof(text));
    memset(&g_rec, 0, sizeof(g_rec));
    g_rec.at[USB_REC_DATA] = data;
    usb_rec_mark(&g_rec, USB_REC_NOTICED, noticed > data ? noticed : now);
    pthread_mutex_unlock(&g_rec_lock);
    if (text[0])
        LOGW(TAG, "USB recovery: hung again before it was done; %s", text);
}

/* What got USB back, for the end of the recovery's log line. */
static void rec_by(const char *by)
{
    pthread_mutex_lock(&g_rec_lock);
    snprintf(g_rec.by, sizeof(g_rec.by), "%s", by);
    pthread_mutex_unlock(&g_rec_lock);
}

void cp_usb_qnx_mark(enum usb_rec_step step)
{
    char text[REC_TEXT] = "";
    pthread_mutex_lock(&g_rec_lock);
    if (usb_rec_mark(&g_rec, step, now_ms()) && step == USB_REC_PICTURE) {
        usb_rec_text(&g_rec, text, sizeof(text));
        memset(&g_rec, 0, sizeof(g_rec));
    }
    pthread_mutex_unlock(&g_rec_lock);
    if (text[0])
        LOGW(TAG, "USB recovery: %s", text);
}

/* libusbdi's thread: record, log, tell the watcher once per attached phone. */
static void on_insert(struct usbd_connection *c, usbd_device_instance_t *in)
{
    int i, fresh = 1, own = 0;
    (void)c;
    if (!IS_PHONE(in->ident.vendor, in->ident.device)) {
        LOGD(TAG, "insert %04x:%04x (not an iPhone) ignored", (unsigned)in->ident.vendor,
             (unsigned)in->ident.device);
        return;
    }
    pthread_mutex_lock(&g_mx);
    for (i = 0; i < g_ninst; i++)
        if (same_dev(&g_inst[i], in))
            fresh = 0;
    if (g_ninst < MAX_INST)
        g_inst[g_ninst++] = *in;
    if (in->path == g_dead_inst.path)
        g_inserts++;
    if (fresh)
        g_unrecovered = 0;
    /* Back from cp_usb_qnx_closed()'s switching. One listed as it hung is from before, its removal still to come. */
    if (fresh && g_early == EARLY_ON && in->path == g_dead_inst.path &&
        (!g_dead || in->config != g_dead_inst.config)) {
        own = early_away();
        g_early = EARLY_NONE;
        g_dead = 0;
        g_hung_gone = 1;                 /* for a session whose end is not told yet; the next open clears it */
    }
    /* The same without the port's switching, and once more after the CarPlay mode request. */
    if (fresh && quick_on() && in->path == g_dead_inst.path && (!g_dead || in->config != g_dead_inst.config)) {
        own = 1;
        g_dead = 0;
        g_hung_gone = 1;
    }
    g_changes++;
    pthread_mutex_unlock(&g_mx);
    LOGI(TAG, "insert path=%u devno=%u gen=%u %04x:%04x class=%02x/%02x/%02x cfg=%u if=%u alt=%u",
         (unsigned)in->path, (unsigned)in->devno, (unsigned)in->generation,
         (unsigned)in->ident.vendor, (unsigned)in->ident.device, (unsigned)in->ident.dclass,
         (unsigned)in->ident.subclass, (unsigned)in->ident.protocol, (unsigned)in->config,
         (unsigned)in->iface, (unsigned)in->alternate);
    if (!fresh)
        return;
    if (!IS_IPHONE(in->ident.vendor, in->ident.device)) {
        LOGI(TAG, "%04x:%04x is no iPhone id: auto-open leaves it alone", (unsigned)in->ident.vendor,
             (unsigned)in->ident.device);
        return;
    }
    if (own)                             /* nobody plugged it in: whether CarPlay connects again is up to the plugin */
        return;
    pthread_mutex_lock(&g_cb_lock);
    if (g_arrived)
        g_arrived(g_arrived_user);
    pthread_mutex_unlock(&g_cb_lock);
}

/* Under g_mx: how long USB has stood still with a write out, 0 if it has not for STALL_MS. */
static int stalled_ms(int64_t now)
{
    int64_t since = 0;
    int i, in_ms = (int)((uint32_t)now - g_last_in);
    for (i = 0; i < 2; i++)
        if (g_out_since[i] && (!since || g_out_since[i] < since))
            since = g_out_since[i];
    if (in_ms < STALL_MS)
        return 0;
    if (since && now - since >= STALL_MS)
        return in_ms < (int)(now - since) ? in_ms : (int)(now - since);
    return g_stalled_at && now - g_stalled_at < STALL_ERR_MS ? in_ms : 0;
}

static void on_remove(struct usbd_connection *c, usbd_device_instance_t *in)
{
    int i, ours = 0, after = -1, running, stalled = 0, hung, told;
    int64_t began;
    (void)c;
    pthread_mutex_lock(&g_mx);
    hung = g_hung_gone || g_dead;
    began = g_unstick_at;
    for (i = 0; i < g_ninst; i++)
        if (g_inst[i].path == in->path && g_inst[i].devno == in->devno) {
            g_inst[i] = g_inst[--g_ninst];
            i--;
        }
    if (g_open && g_open->inst.path == in->path && g_open->inst.devno == in->devno) {
        ours = now_ms() < g_open->reconfig_until ? 2 : 1;
        if (ours == 1)
            g_open->gone = 1;
    }
    running = g_unstick_on;
    if (ours == 1 && g_unstick_at) {
        after = (int)(now_ms() - g_unstick_at);
        g_unstick_at = 0;
    }
    if (ours == 1 && (g_dead || running || (after >= 0 && after < UNSTICK_REMOVED_MS)))
        g_hung_gone = 1;
    else if (ours == 1 && !g_hung_gone && (stalled = stalled_ms(now_ms())) != 0) {
        g_hung_gone = 1;                 /* before unstick() looked */
        g_hangs++;
    }
    hung = g_hung_gone && !hung;
    if (g_dead && g_dead_inst.path == in->path && g_dead_inst.devno == in->devno)
        g_dead = 0;              /* io-usb still sees the port: no restart needed */
    if (in->path == g_dead_inst.path)
        g_removals++;
    g_changes++;
    told = g_quick != QUICK_NONE;        /* the recovery's log line has begun with the reset */
    pthread_mutex_unlock(&g_mx);
    if (hung && !told)
        rec_start(began);
    LOGI(TAG, "remove path=%u devno=%u gen=%u cfg=%u if=%u%s", (unsigned)in->path,
         (unsigned)in->devno, (unsigned)in->generation, (unsigned)in->config, (unsigned)in->iface,
         ours == 1 ? ": the open iPhone is gone"
                   : ours == 2 ? " (during our configuration change: not taken as unplugged)" : "");
    if (stalled) {
        cp_hangrec_open();
        cp_hangrec(CP_LOG_WARN, TAG, "the iPhone was reported removed after nothing had moved on USB for %d ms with a write "
                                     "out: taken as a USB hang, not as unplugged", stalled);
        cp_hangrec_close();
    } else if (after >= 0) {
        cp_hangrec_open();
        cp_hangrec(CP_LOG_WARN, TAG, "the iPhone was reported removed %d ms after the attempt to get the controller "
                                     "going", after);
        if (!running)
            cp_hangrec_close();          /* else unstick()'s own */
    }
}

/* Under g_conn_lock. 0 or -1. */
static int conn_open_locked(void)
{
    static usbd_funcs_t funcs = {_USBDI_NFUNCS, on_insert, on_remove, NULL};
    static usbd_device_ident_t apple = {CP_USB_APPLE_VENDOR, USBD_CONNECT_WILDCARD,
                                        USBD_CONNECT_WILDCARD, USBD_CONNECT_WILDCARD,
                                        USBD_CONNECT_WILDCARD};
    usbd_connect_parm_t cp;
    int rc;
    memset(&cp, 0, sizeof(cp));
    cp.vusb = USB_VERSION;
    cp.vusbd = USBD_VERSION;
    cp.ident = &apple;
    cp.funcs = &funcs;
    cp.connect_wait = 5;
    rc = usbd_connect(&cp, &g_conn);
    if (rc != EOK) {
        LOGE(TAG, "usbd_connect: %s (%d): io-usb not reachable", strerror(rc), rc);
        g_conn = NULL;
        return -1;
    }
    LOGI(TAG, "connected to io-usb");
    return 0;
}

static int conn_get(void)
{
    int rc = 0;
    pthread_mutex_lock(&g_conn_lock);
    if (!g_conn)
        rc = conn_open_locked();
    if (rc == 0)
        g_refs++;
    pthread_mutex_unlock(&g_conn_lock);
    return rc;
}

/* Under g_conn_lock: ends g_conn, whatever the reference count. usbd_disconnect() frees every device attached through
 * the connection. */
static void conn_drop_locked(const char *why)
{
    if (!g_conn)
        return;
    usbd_disconnect(g_conn);
    g_conn = NULL;
    pthread_mutex_lock(&g_mx);
    g_ninst = 0;
    pthread_mutex_unlock(&g_mx);
    LOGI(TAG, "disconnected from io-usb%s", why);
}

/* Reconnect to io-usb while keeping the reference count. After usbd_select_config,
 * io-usb does not report the new configuration's interfaces to an existing
 * connection; a fresh usbd_connect enumerates every interface of the active
 * configuration. Only call while nothing is attached. */
static int conn_renew(void)
{
    int rc = 0;
    pthread_mutex_lock(&g_conn_lock);
    conn_drop_locked(" (to see the new configuration's interfaces)");
    if (g_refs > 0)
        rc = conn_open_locked();
    pthread_mutex_unlock(&g_conn_lock);
    return rc;
}

static void conn_put(void)
{
    pthread_mutex_lock(&g_conn_lock);
    if (g_refs > 0 && --g_refs == 0)
        conn_drop_locked("");
    pthread_mutex_unlock(&g_conn_lock);
}

/* The first iPhone in the table that is not skip; among its interfaces the
 * lowest numbered (what libcicaa attaches). */
static int pick_phone(usbd_device_instance_t *out, const usbd_device_instance_t *skip)
{
    int i, found = 0;
    pthread_mutex_lock(&g_mx);
    for (i = 0; i < g_ninst; i++) {
        if (skip && same_dev(&g_inst[i], skip))
            continue;
        if (!found) {
            *out = g_inst[i];
            found = 1;
        } else if (same_dev(&g_inst[i], out) && g_inst[i].iface < out->iface) {
            *out = g_inst[i];
        }
    }
    pthread_mutex_unlock(&g_mx);
    return found;
}

/* io-usb's instance for interface iface of configuration config of the same
 * phone as dev (io-usb reports each interface as an instance of its own). */
static int find_iface(const usbd_device_instance_t *dev, int config, int iface,
                      usbd_device_instance_t *out)
{
    int i, found = 0;
    pthread_mutex_lock(&g_mx);
    for (i = 0; i < g_ninst && !found; i++)
        if (g_inst[i].path == dev->path && g_inst[i].devno == dev->devno &&
            g_inst[i].config == (_uint32)config && g_inst[i].iface == (_uint32)iface) {
            *out = g_inst[i];
            found = 1;
        }
    pthread_mutex_unlock(&g_mx);
    return found;
}

static void in_log_add(struct in_log *l, uint32_t ms, uint32_t len)
{
    unsigned n = l->n;
    l->at[n % IN_LOG].ms = ms;
    l->at[n % IN_LOG].len = len;
    l->n = n + 1;
}

/* " bytes@ms before now", newest first. */
static void in_log_text(const struct in_log *l, uint32_t now, char *out, size_t size)
{
    unsigned n = l->n, i;
    size_t at = 0;
    out[0] = 0;
    for (i = 1; i <= IN_LOG && i <= n && at < size; i++)
        at += (size_t)snprintf(out + at, size - at, " %u@%u", (unsigned)l->at[(n - i) % IN_LOG].len,
                               (unsigned)(now - l->at[(n - i) % IN_LOG].ms));
}

/* ---------------- guard bytes after the bulk IN buffers ----------------
 *
 * A pattern right after each: a controller that writes on past a buffer's end changes it. After each transfer only its
 * first two words are looked at (libusbdi's memory is uncached, each read goes to the bus, and an overrun starts there),
 * at a hang all of it.
 *
 * And before each transfer a mark at the start of each 512 bytes (a high-speed packet) of its buffer: at a hang, or after
 * an overrun, the ones that are gone show which of these blocks the controller has written, in each buffer. */
#define IN_GUARD 4096                       /* in cars all of 1024 was written over */
#define BLOCK 512
#define BLOCK_WORD(i) (0xc35aa5c3u ^ (uint32_t)(i) * 0x01010101u)
#define GUARD_WORDS (IN_GUARD / 4)
#define GUARD_WORD(i) (0x5ac3a53cu ^ (uint32_t)(i) * 0x01010101u)
#define MAX_GUARDS 8               /* 3 a session, and what a transfer that never ended keeps */
static pthread_mutex_t g_guard_lock = PTHREAD_MUTEX_INITIALIZER;
static struct guard {
    volatile uint32_t *at;                  /* NULL: free */
    const char *name;
    int nth;                                /* which of the pipe's buffers */
    volatile int out;                       /* a transfer into it is submitted */
    uint32_t phys;                          /* where the controller writes: the guard's physical address, 0: not known */
    unsigned size;                          /* of the buffer before it */
} g_guard[MAX_GUARDS];                      /* under g_guard_lock, as is their memory's end */
static unsigned g_overruns;                 /* under g_guard_lock */

static void guard_fill(volatile uint32_t *at)
{
    int i;
    for (i = 0; i < GUARD_WORDS; i++)
        at[i] = GUARD_WORD(i);
}

/* The physical address of libusbdi's memory at p, 0: not known. */
static uint32_t phys_of(const uint8_t *p)
{
#if defined(__SH4__) && !defined(CP_USBDI_H)
    off64_t phys = 0;
    size_t contig = 0;
    return mem_offset64((void *)p, NOFD, 1, &phys, &contig) == 0 ? (uint32_t)phys : 0;
#else
    return (uint32_t)(uintptr_t)p;
#endif
}

/* at: the end of the buffer of size bytes. */
static void guard_add(uint8_t *at, const char *name, int nth, size_t size)
{
    uint32_t phys = phys_of(at);
    int i;
    guard_fill((volatile uint32_t *)(void *)at);
    pthread_mutex_lock(&g_guard_lock);
    for (i = 0; i < MAX_GUARDS && g_guard[i].at; i++)
        ;
    if (i < MAX_GUARDS) {
        g_guard[i].at = (volatile uint32_t *)(void *)at;
        g_guard[i].name = name;
        g_guard[i].nth = nth;
        g_guard[i].out = 0;
        g_guard[i].phys = phys;
        g_guard[i].size = (unsigned)size;
    }
    pthread_mutex_unlock(&g_guard_lock);
}

static void guard_del(uint8_t *at)
{
    int i;
    pthread_mutex_lock(&g_guard_lock);
    for (i = 0; i < MAX_GUARDS; i++)
        if (g_guard[i].at == (volatile uint32_t *)(void *)at)
            g_guard[i].at = NULL;
    pthread_mutex_unlock(&g_guard_lock);
}

/* The buffer that ends at at gets a transfer (1), or it has ended (0). Without the lock: the entry is the caller's own. */
static void in_mark(uint8_t *at, int out)
{
    unsigned i, k;
    for (i = 0; i < MAX_GUARDS; i++)
        if (g_guard[i].at == (volatile uint32_t *)(void *)at) {
            for (k = 0; out && k < g_guard[i].size / BLOCK; k++)
                *(volatile uint32_t *)(void *)(at - g_guard[i].size + k * BLOCK) = BLOCK_WORD(k);
            g_guard[i].out = out;
        }
}

/* The blocks of a buffer and of its guard: w written, - not. */
static void blocks_text(const struct guard *g, char *out, size_t size)
{
    const volatile uint8_t *b = (const volatile uint8_t *)g->at - g->size;
    unsigned k, n = g->size / BLOCK, at = 0, w;
    for (k = 0; k < n && at + 3 < size; k++)
        out[at++] = *(const volatile uint32_t *)(const volatile void *)(b + k * BLOCK) == BLOCK_WORD(k) ? '-' : 'w';
    if (at + 3 < size)
        out[at++] = '|';
    for (k = 0; k < IN_GUARD / BLOCK && at + 1 < size; k++) {
        int hit = 0;
        for (w = k * BLOCK / 4; w < (k + 1) * BLOCK / 4; w++)
            hit |= g->at[w] != GUARD_WORD(w);
        out[at++] = hit ? 'w' : '-';
    }
    out[at] = 0;
}

/* All of a guard: the bytes up to the last changed word, 0 if none. A changed one is logged (what is in it is the
 * phone's: not that) and filled again. Under g_guard_lock. */
static unsigned guard_check(struct guard *g)
{
    volatile uint32_t *at = g->at;
    char blocks[80];
    unsigned i, end = 0, first = 0;
    for (i = 0; i < GUARD_WORDS; i++)
        if (at[i] != GUARD_WORD(i)) {
            if (!end)
                first = i * 4;
            end = (i + 1) * 4;
        }
    if (!end)
        return 0;
    blocks_text(g, blocks, sizeof(blocks));
    if (g_overruns++ < 20)
        cp_hangrec(CP_LOG_ERROR, TAG, "%s buffer %d: OVERRUN, the controller wrote past the end of the buffer: %u of %u "
                                      "guard bytes, changed from offset %u to %u; 512-byte blocks written: %s", g->name,
                   g->nth, end, IN_GUARD, first, end - 1, blocks);
    /* Is it the same as what is in the buffer, or as the packet before, or one value: garbage of the controller's? Told
     * without the bytes, which may be the phone's. */
    if (g_overruns <= 20) {
        const volatile uint32_t *b = (const volatile uint32_t *)(const volatile void *)((const volatile uint8_t *)at - g->size);
        char sums[(IN_GUARD / BLOCK + 4) * 9 + 1];
        size_t n = 0;
        int k, w;
        for (k = -4; k < IN_GUARD / BLOCK; k++) {
            const volatile uint32_t *p = k < 0 ? b + (k + 4) * (BLOCK / 4) : at + k * (BLOCK / 4);
            uint32_t sum = 0;
            for (w = 0; w < BLOCK / 4 && (k >= 0 || (unsigned)(k + 5) * BLOCK <= g->size); w++)
                sum = (sum << 5 | sum >> 27) ^ p[w];
            n += (size_t)snprintf(sums + n, sizeof(sums) - n, " %08x", (unsigned)sum);
        }
        cp_hangrec(CP_LOG_INFO, TAG, "%s buffer %d: checksums of its first four 512-byte blocks, then of the guard's:%s",
                   g->name, g->nth, sums);
    }
    guard_fill(at);
    return end;
}

/* After a transfer into the buffer that ends at at. */
static void guard_look(uint8_t *at)
{
    volatile uint32_t *g = (volatile uint32_t *)(void *)at;
    int i;
    in_mark(at, 0);
    if (g[0] == GUARD_WORD(0) && g[1] == GUARD_WORD(1))
        return;
    pthread_mutex_lock(&g_guard_lock);
    for (i = 0; i < MAX_GUARDS; i++)
        if (g_guard[i].at == g)
            (void)guard_check(&g_guard[i]);
    pthread_mutex_unlock(&g_guard_lock);
}

static void guard_evidence(void)
{
    unsigned i, n = 0, bad = 0;
    pthread_mutex_lock(&g_guard_lock);
    for (i = 0; i < MAX_GUARDS; i++)
        if (g_guard[i].at) {
            char blocks[80];
            n++;
            blocks_text(&g_guard[i], blocks, sizeof(blocks));      /* before the guard is filled again */
            cp_hangrec(CP_LOG_INFO, TAG, "%s buffer %d at physical %08x+%u, %s: 512-byte blocks (w written, - not, after | "
                                         "past its end): %s", g_guard[i].name, g_guard[i].nth,
                       (unsigned)(g_guard[i].phys - (g_guard[i].phys ? g_guard[i].size : 0)), g_guard[i].size,
                       g_guard[i].out ? "submitted" : "not submitted", blocks);
            bad += guard_check(&g_guard[i]) != 0;
        }
    cp_hangrec(CP_LOG_INFO, TAG, "guard bytes after the bulk IN buffers: %u of %u changed; overruns so far: %u", bad, n,
               g_overruns);
    pthread_mutex_unlock(&g_guard_lock);
}

/* What a hang looks like, for the log and the hang's record (usb_hangrec.h). quick: a few ms, what the controller shows
 * before it is touched; else it is also watched for 160 ms. */
static void hang_evidence(const char *when, int quick)
{
    uint32_t now = (uint32_t)now_ms();
    int i;
    cp_hangrec(CP_LOG_INFO, TAG, "last bulk IN %u ms ago, last bulk OUT %u ms ago", (unsigned)(now - g_last_in),
               (unsigned)(now - g_last_out));
    for (i = 0; i < 2; i++) {
        char text[IN_LOG * 22 + 1];
        in_log_text(&g_in_log[i], now, text, sizeof(text));
        cp_hangrec(CP_LOG_INFO, TAG, "last transfers of %s (bytes@ms ago):%s", g_in_log[i].name, text);
    }
    guard_evidence();
    cp_ehci_log(when);
    cp_ehci_log_chip(when);
    cp_ehci_log_queues(quick);
}

/* The phone stopped answering while io-usb still lists it, for ms. The session ends as for an unplugged phone, at once
 * instead of after several 5 s waits; the next open gets USB going again (recover_usb). */
static void link_dead(struct qdev *q, const char *what, int ms, int stuck)
{
    int first, told;
    int64_t began;
    pthread_mutex_lock(&g_mx);
    first = !g_dead;
    told = g_quick != QUICK_NONE;
    began = g_unstick_at;
    g_dead = 1;
    g_dead_inst = q->inst;
    q->gone = 1;
    if (first && (!q->unsticks || g_unstick_ok))
        g_hangs++;                       /* else the one unstick() has counted and could not help */
    pthread_mutex_unlock(&g_mx);
    if (first) {
        if (!told)
            rec_start(began);
        cp_hangrec_open();
        cp_hangrec(CP_LOG_ERROR, TAG, "the USB link is dead (%s): nothing in or out for %d ms and the iPhone not "
                                      "reported removed%s", what, ms,
                   stuck ? ", the controller no longer runs its queues" : "");
        hang_evidence("at the hang", 0);
        cp_hangrec_close();
    }
}

/* Is the phone of g_dead still listed, in the configuration it hung in? A replugged one that io-usb noticed is
 * gone or back in configuration 1. Waits a moment for a new connection's list. */
static int still_dead(void)
{
    int i, t, has = 0;
    for (t = 0; t < 10 && !has && g_dead; t++) {
        if (t)
            sleep_ms(50);
        pthread_mutex_lock(&g_mx);
        for (i = 0; i < g_ninst; i++)
            if (same_dev(&g_inst[i], &g_dead_inst) && g_inst[i].config == g_dead_inst.config)
                has = 1;
        pthread_mutex_unlock(&g_mx);
    }
    if (!has)
        g_dead = 0;
    return has;
}

/* Nothing on any port, neither the EHCI's nor a companion's. */
static int nothing_plugged_in(void)
{
    return cp_ehci_connected() == 0 && cp_ehci_port_owned() == 0;
}

/* Is a phone plugged in that io-usb has not reported since the last recover_usb()? Waits a moment for a new
 * connection's list. */
static int still_unrecovered(int (*cancelled)(void))
{
    int t;
    for (t = 0; t < 10 && g_unrecovered && !(cancelled && cancelled()); t++)
        sleep_ms(50);
    return g_unrecovered && !(cancelled && cancelled()) && !nothing_plugged_in();
}

/* Ends io-usb, starts it again and connects to the new one. Nothing may be attached. The connections are closed
 * only once it is gone: usbd_disconnect() waits for an io-usb that is stuck, but not for one that is dead.
 * 0, -1, or 1 if io-usb was left running as it is. */
static int restart_io_usb(void)
{
    int rc;
    rec_by("io-usb's restart");
    LOGW(TAG, "%s: restarting io-usb", g_down ? "io-usb was ended" : "USB hangs");
    cp_ehci_log("before the restart");
    rc = cp_iousb_stop();
    if (rc != -1)
        g_down = 1;
    if (rc == -1 && !g_down)
        return 1;
    if (rc != 0) {
        g_lost = 1;
        LOGE(TAG, "USB is down: io-usb could not be ended cleanly");
        return -1;
    }
    if (g_restart_hook)
        g_restart_hook(0);
    pthread_mutex_lock(&g_conn_lock);
    conn_drop_locked(" (io-usb was ended)");
    pthread_mutex_unlock(&g_conn_lock);
    pthread_mutex_lock(&g_mx);
    g_ninst = 0;
    pthread_mutex_unlock(&g_mx);
    g_dead = 0;
    rc = cp_iousb_start();
    if (rc == 0) {
        g_down = 0;
        rc = conn_renew();
        g_unrecovered = rc != 0;
        if (rc != 0) {
            g_lost = 1;
            LOGE(TAG, "USB is down: io-usb was started again, but cannot be reached");
        }
    } else {
        g_lost = 1;
        LOGE(TAG, "USB is down: io-usb was ended and does not start again. No USB until the CIC restarts");
    }
    if (rc == 0 && g_restart_hook)
        g_restart_hook(1);
    cp_ehci_log(rc == 0 ? "after the restart" : "after the failed restart");
    return rc;
}

/* The phone of g_dead was reported removed and is listed again on its bus. */
static int phone_back(void)
{
    int i, back = 0;
    pthread_mutex_lock(&g_mx);
    for (i = 0; i < g_ninst && !g_dead; i++)
        if (g_inst[i].path == g_dead_inst.path &&
            (IS_IPHONE(g_inst[i].ident.vendor, g_inst[i].ident.device) ||
             g_inst[i].ident.device == g_dead_inst.ident.device))
            back = 1;
    pthread_mutex_unlock(&g_mx);
    return back;
}

/* Switches the phone's port off for off_ms and on again: io-usb takes it as an unplug and a replug. 0, or -1 if that was
 * not possible. *removals, *inserts: for port_back(). */
static int switch_port(int off_ms, unsigned *removals, unsigned *inserts)
{
    int rc;
    pthread_mutex_lock(&g_mx);
    *removals = g_removals;
    pthread_mutex_unlock(&g_mx);
    LOGW(TAG, "USB hangs: switching the port off for %d ms and on", off_ms);
    cp_usb_qnx_mark(USB_REC_PORT_OFF);
    if (off_ms != PORT_OFF_MS)
        rec_by("the port's power, the second time for longer");
    else if (!g_rec.by[0])               /* else it says why the quick recovery did not do */
        rec_by("the port's power");
    rc = cp_ehci_port_cycle(off_ms);
    pthread_mutex_lock(&g_mx);
    *inserts = g_inserts;                /* one reported while the port was off is from before */
    g_unrecovered = 1;
    pthread_mutex_unlock(&g_mx);
    return rc;
}

/* After switch_port(): 0 = the phone is back on its high-speed bus, or it is not plugged in any more; -1 = it did not
 * help until then (or fell back to a companion controller). */
static int port_back(int64_t until, unsigned removals, unsigned inserts, int (*cancelled)(void))
{
    int tick, removed = 0;
    _uint8 dead_path;
    _uint32 dead_pid;
    pthread_mutex_lock(&g_mx);
    dead_path = g_dead_inst.path;
    dead_pid = g_dead_inst.ident.device;
    pthread_mutex_unlock(&g_mx);
    for (tick = 0; now_ms() < until && !(cancelled && cancelled()); sleep_ms(100), tick++) {
        int i, back = 0, wrong_path = 0, left;
        _uint8 other_path = 0;
        pthread_mutex_lock(&g_mx);
        left = g_removals != removals;
        if (!g_dead && g_ninst > 0) {
            for (i = 0; i < g_ninst; i++) {
                if (!IS_IPHONE(g_inst[i].ident.vendor, g_inst[i].ident.device) &&
                    g_inst[i].ident.device != dead_pid)
                    continue;
                if (g_inst[i].path == dead_path) {
                    /* Else listed from before the port was off, its removal still to come. */
                    back = left || g_inserts != inserts;
                } else {
                    wrong_path = 1;
                    other_path = g_inst[i].path;
                }
            }
        }
        pthread_mutex_unlock(&g_mx);
        if (back) {
            LOGI(TAG, "the iPhone is back after its port was switched on");
            return 0;
        }
        if (wrong_path) {
            LOGW(TAG, "the iPhone came back on another bus path=%u (was %u, full speed?)", (unsigned)other_path,
                 (unsigned)dead_path);
            return -1;
        }
        if (left && !removed) {
            removed = 1;
            if (until < now_ms() + PORT_BACK_MS)
                until = now_ms() + PORT_BACK_MS;
        }
        if (tick % 5 == 0 && cp_ehci_port_owned() == 1) {
            LOGW(TAG, "EHCI handed the port to a companion controller (PORT_OWNER)");
            return -1;
        }
    }
    if (cancelled && cancelled())
        return -1;
    if (!g_dead && cp_ehci_port_owned() == 1) {
        LOGW(TAG, "EHCI handed the port to a companion controller (PORT_OWNER)");
        return -1;
    }
    if (!g_dead && nothing_plugged_in()) {
        LOGI(TAG, "io-usb reported the iPhone removed, and nothing is plugged in");
        return 0;
    }
    LOGW(TAG, "the iPhone did not come back (%s)", g_dead ? "no removal reported" : "removed, not inserted again");
    return -1;
}

static int cycle_port(int off_ms, int back_ms, int (*cancelled)(void))
{
    unsigned removals, inserts;
    if (switch_port(off_ms, &removals, &inserts) != 0)
        return -1;
    return port_back(now_ms() + back_ms, removals, inserts, cancelled);
}

static void *early_main(void *arg)
{
    unsigned removals, inserts;
    int rc = switch_port(PORT_OFF_MS, &removals, &inserts);
    (void)arg;
    pthread_mutex_lock(&g_mx);
    g_early_removals = removals;
    g_early_inserts = inserts;
    g_early_on = now_ms();
    g_early = rc == 0 ? EARLY_ON : EARLY_NONE;    /* else the next open does it all */
    pthread_mutex_unlock(&g_mx);
    return NULL;
}

static void *quick_main(void *arg);

/* One look at the port after a hang. since: when the watch began, empty: since when the port is empty, 0 = it is not. When
 * the phone was unplugged, and at the latest after WATCH_MS, the hang is over: a replug counts as one, the next open leaves
 * whatever else is on the port alone and may be a wireless one, and a later session's end is no hang. 0 = nothing left to
 * watch. */
static int watch_step(unsigned id, int64_t since, int64_t *empty)
{
    int64_t now = now_ms();
    int nothing = nothing_plugged_in(), over, dead;
    if (!nothing)
        *empty = 0;
    else if (!*empty)
        *empty = now;
    pthread_mutex_lock(&g_mx);
    if (id != g_watch_id || g_open || g_early == EARLY_RUNS || quick_on() ||
        (g_early == EARLY_NONE && !g_hung_gone && !g_dead)) {
        pthread_mutex_unlock(&g_mx);
        return 0;                        /* settled, or another session has the phone */
    }
    nothing = nothing && now - *empty >= WATCH_EMPTY_MS;
    over = nothing || now - since >= WATCH_MS;
    if (over) {
        g_early = EARLY_NONE;
        g_hung_gone = 0;
    }
    if (nothing)
        g_unrecovered = 0;               /* else whatever is on the port at the next open loses its power */
    dead = g_dead;
    pthread_mutex_unlock(&g_mx);
    if (nothing) {
        if (dead && conn_get() == 0) {   /* nobody may have been connected to io-usb as it left */
            (void)still_dead();
            conn_put();
        }
        LOGI(TAG, "the iPhone was unplugged after the USB hang%s", g_dead ? ", but io-usb still lists it" : "");
    }
    return !over;
}

static void watch_port(unsigned id)
{
    int64_t since = now_ms(), empty = 0;
    while (watch_step(id, since, &empty))
        sleep_ms(WATCH_TICK_MS);
}

/* cp_usb_qnx_closed()'s thread. arg: the watch's number * 4, and what comes before it. */
enum { CLOSED_WATCH, CLOSED_PORT, CLOSED_QUICK };
static void *closed_main(void *arg)
{
    unsigned what = (unsigned)(uintptr_t)arg;
    if (what % 4 == CLOSED_QUICK)
        quick_main(NULL);
    else if (what % 4 == CLOSED_PORT)
        early_main(NULL);
    watch_port(what / 4);
    return NULL;
}

/* The phone needs about 4.6 s from the port's power on until io-usb lists it. So the port is switched as soon as the hung
 * session has let go of the phone, on a thread of its own, while the session and its picture are still being closed; not
 * before that, as nothing may be attached then and the OHCIs have to be back at work. */
void cp_usb_qnx_closed(void)
{
    pthread_attr_t a;
    pthread_t t;
    int go, quick, watch;
    unsigned what;
    pthread_mutex_lock(&g_mx);
    /* Not for a session that went on after all, and ends well much later. */
    quick = g_quick == QUICK_RESET && !g_open && g_early != EARLY_RUNS &&
            (g_dead || g_hung_gone || now_ms() - g_quick_at < QUICK_BACK_MS);
    go = !quick && g_dead && !g_open && g_early != EARLY_RUNS && g_quick != QUICK_RUNS && g_quick != QUICK_HOLDS;
    if (go)
        g_early = EARLY_RUNS;
    if (quick)
        g_quick_want = 0;
    if (g_quick != QUICK_RUNS && g_quick != QUICK_HOLDS)
        g_quick = quick ? QUICK_RUNS : QUICK_NONE;
    /* Removed at the hang: it comes back by itself, only the watch is needed. */
    watch = !go && !quick && g_hung_gone && !g_open && g_early != EARLY_RUNS && !quick_on();
    if (go || quick || watch)
        g_watch_id++;
    what = g_watch_id * 4 + (quick ? CLOSED_QUICK : go ? CLOSED_PORT : CLOSED_WATCH);
    pthread_mutex_unlock(&g_mx);
    cp_usb_qnx_mark(USB_REC_LET_GO);
    if (!go && !quick && !watch)
        return;
    pthread_attr_init(&a);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&t, &a, closed_main, (void *)(uintptr_t)what) != 0 && !watch)
        g_early = g_quick = EARLY_NONE;
    pthread_attr_destroy(&a);
}

/* What recover_usb() has tried in this open. */
enum { TRIED_NONE, TRIED_PORT, TRIED_PORT_LONG, TRIED_IO_USB };

/* Gets a hung USB going: the port, the port for longer, and if that does not help, io-usb, unless it could not be
 * started again. *step, TRIED_NONE for a new open: what was tried. Nothing may be attached. 0 or -1. */
static int recover_usb(int *step, int (*cancelled)(void))
{
    int rc;
    while (*step < TRIED_PORT_LONG && !g_down) {
        int longer = *step + 1 == TRIED_PORT_LONG;
        if (cancelled && cancelled())    /* Disconnect: the port keeps its power, the next open looks again */
            return -1;
        if (phone_back()) {
            LOGI(TAG, "the iPhone is back: its port stays on");
            g_unrecovered = 0;
            return 0;
        }
        ++*step;
        if (g_early == EARLY_ON) {       /* the port was switched when the session ended: only the wait is left */
            int back;
            LOGI(TAG, "the port is on again since %d ms: waiting for the iPhone", (int)(now_ms() - g_early_on));
            back = port_back(g_early_on + PORT_BACK_MS, g_early_removals, g_early_inserts, cancelled);
            if (back == 0 || !(cancelled && cancelled()))
                g_early = EARLY_NONE;
            if (back == 0) {
                g_unrecovered = 0;
                return 0;
            }
        } else if (cycle_port(longer ? PORT_OFF_LONG_MS : PORT_OFF_MS, longer ? PORT_BACK_LONG_MS : PORT_BACK_MS,
                              cancelled) == 0) {
            g_unrecovered = 0;
            return 0;
        }
        if (cancelled && cancelled())
            return -1;
    }
    *step = TRIED_IO_USB;
    if ((rc = restart_io_usb()) != 1)
        return rc;
    if (!g_dead) {
        LOGW(TAG, "io-usb has let go of the iPhone: waiting for it to come back");
        return 0;
    }
    g_lost = 2;
    LOGE(TAG, "USB still hangs and io-usb was not restarted: replug the iPhone, or restart the CIC");
    return -1;
}

static void log_ifaces(const usbd_device_instance_t *dev)
{
    int i;
    pthread_mutex_lock(&g_mx);
    for (i = 0; i < g_ninst; i++)
        if (g_inst[i].path == dev->path && g_inst[i].devno == dev->devno)
            LOGI(TAG, "  io-usb has cfg=%u if=%u alt=%u class=%02x/%02x/%02x",
                 (unsigned)g_inst[i].config, (unsigned)g_inst[i].iface, (unsigned)g_inst[i].alternate,
                 (unsigned)g_inst[i].ident.dclass, (unsigned)g_inst[i].ident.subclass,
                 (unsigned)g_inst[i].ident.protocol);
    pthread_mutex_unlock(&g_mx);
}

static int table_has(const usbd_device_instance_t *d)
{
    int i, has = 0;
    pthread_mutex_lock(&g_mx);
    for (i = 0; i < g_ninst; i++)
        if (same_dev(&g_inst[i], d))
            has = 1;
    pthread_mutex_unlock(&g_mx);
    return has;
}

/* ---------------- attach, control transfers ---------------- */

static struct qdev *q_attach(const usbd_device_instance_t *in, int *err)
{
    struct qdev *q = calloc(1, sizeof(*q));
    struct usbd_desc_node *node;
    usbd_device_descriptor_t *dd;
    usbd_device_instance_t inst = *in;
    int rc;
    *err = ENOMEM;
    if (!q)
        return NULL;
    if (conn_get() != 0) {
        free(q);
        *err = ESRCH;
        return NULL;
    }
    pthread_mutex_lock(&g_conn_lock);
    rc = g_conn ? usbd_attach(g_conn, &inst, 0, &q->dev) : ESRCH;
    pthread_mutex_unlock(&g_conn_lock);
    if (rc != EOK) {
        *err = rc;
        conn_put();
        free(q);
        return NULL;
    }
    q->inst = *in;
    pthread_mutex_init(&q->ctl_lock, NULL);
    dd = usbd_device_descriptor(q->dev, &node);
    if (!dd || usbd_open_pipe(q->dev, (usbd_descriptors_t *)dd, &q->ctl) != EOK) {
        LOGE(TAG, "no default control pipe on the iPhone");
        usbd_detach(q->dev);
        pthread_mutex_destroy(&q->ctl_lock);
        conn_put();
        free(q);
        *err = EIO;
        return NULL;
    }
    q->refs = 1;
    *err = 0;
    return q;
}

static void q_put(struct qdev *q)
{
    int last, rc;
    pthread_mutex_lock(&g_mx);
    last = --q->refs == 0;
    if (last && g_open == q)
        g_open = NULL;
    pthread_mutex_unlock(&g_mx);
    if (!last)
        return;
    if (q->ctl)
        usbd_close_pipe(q->ctl);
    rc = usbd_detach(q->dev);
    if (rc != EOK)
        LOGW(TAG, "usbd_detach cfg=%u if=%u: %s (%d): left attached", (unsigned)q->inst.config,
             (unsigned)q->inst.iface, strerror(rc), rc);
    pthread_mutex_destroy(&q->ctl_lock);
    free(q);
    conn_put();
}

/* Attach interface iface (of configuration config) of the phone q is attached
 * to. On QNX io-usb (B1009-500-1019C), pipes only work through the attachment
 * of their own interface (bulk transfers on usbmux endpoints opened via the
 * interface 0 attachment fail with ENODEV). After a configuration change
 * io-usb reports the new interfaces asynchronously, so wait up to
 * IFACE_WAIT_MS for them. */
#define IFACE_WAIT_MS 3000
static struct qdev *attach_iface(struct qdev *q, int config, int iface, const char *what)
{
    usbd_device_instance_t in;
    int64_t until = now_ms() + IFACE_WAIT_MS;
    struct qdev *s;
    int err = 0;
    while (!find_iface(&q->inst, config, iface, &in)) {
        if (q->gone || now_ms() >= until) {
            LOGE(TAG, "%s: io-usb reported no interface %d of configuration %d%s", what, iface,
                 config, q->gone ? " (the iPhone is gone)" : " in 3 s");
            log_ifaces(&q->inst);
            return NULL;
        }
        sleep_ms(50);
    }
    if (in.config == q->inst.config && in.iface == q->inst.iface) {
        pthread_mutex_lock(&g_mx);
        q->refs++;
        pthread_mutex_unlock(&g_mx);
        return q;
    }
    if (!(s = q_attach(&in, &err))) {
        LOGE(TAG, "%s: usbd_attach interface %d: %s (%d)%s", what, iface, strerror(err), err,
             err == EBUSY ? ": another driver holds it" : "");
        return NULL;
    }
    LOGI(TAG, "%s: attached interface %d of configuration %d", what, iface, config);
    return s;
}

/* A control transfer on the default pipe, synchronous. request_type is
 * bmRequestType: bit 7 the direction, the rest goes to usbd_setup_vendor's
 * rtype. Returns the bytes transferred or -1. */
static int q_control(struct qdev *q, uint8_t request_type, uint8_t request, uint16_t value,
                     uint16_t index, uint8_t *data, uint16_t len, int timeout_ms)
{
    struct usbd_urb *urb;
    uint8_t *buf = NULL;
    _uint32 st = 0, got = 0;
    int in = (request_type & 0x80) != 0, rc;
    if (q->gone)
        return -1;
    pthread_mutex_lock(&q->ctl_lock);
    urb = usbd_alloc_urb(NULL);
    if (len)
        buf = usbd_alloc(len);
    if (!urb || (len && !buf)) {
        if (urb)
            usbd_free_urb(urb);
        if (buf)
            usbd_free(buf);
        pthread_mutex_unlock(&q->ctl_lock);
        return -1;
    }
    if (!in && len)
        memcpy(buf, data, len);
    usbd_setup_vendor(urb, in ? URB_DIR_IN | URB_SHORT_XFER_OK : URB_DIR_OUT, request,
                      request_type & 0x7f, value, index, buf, len);
    rc = usbd_io(urb, q->ctl, NULL, NULL, (_uint32)timeout_ms);
    usbd_urb_status(urb, &st, &got);
    if (rc == EOK && (st & USBD_URB_STATUS_MASK) == USBD_STATUS_CMP) {
        if (got > len)
            got = len;
        if (in && got)
            memcpy(data, buf, got);
    } else {
        LOGD(TAG, "control %02x/%02x value %u index %u: rc %d status 0x%08x", request_type,
             request, value, index, rc, (unsigned)st);
        rc = -1;
    }
    if (buf)
        usbd_free(buf);
    usbd_free_urb(urb);
    pthread_mutex_unlock(&q->ctl_lock);
    return rc == EOK ? (int)got : -1;
}

/* ---------------- one direction of a bulk pipe ---------------- */

/* The NCM IN pipe's two buffers (bulk_in_view): libusbdi's (DMA target, mapped uncached) and how we read it. */
struct inbuf {
    struct usbd_urb *urb;    /* pre-configured URB for buf (ib[0] reuses x->urb; ib[1] has its own) */
    uint8_t *mem;            /* what usbd_alloc returned (usbd_free takes this one) */
    uint8_t *buf;            /* the first 32-byte line inside mem: what the URB is given */
    const uint8_t *view;     /* buf itself, or a cached mapping of the same memory */
    void *map;               /* that mapping (munmap), or NULL */
    size_t map_len;
};

struct xfer {
    struct usbd_pipe *pipe;
    struct usbd_urb *urb;
    uint8_t *buf;            /* what xfer_submit submits; NCM IN: ib[cur].buf */
    size_t size;
    unsigned mps;
    pthread_mutex_t m;
    pthread_cond_t c;
    int done;            /* under m: the callback came */
    int pending;         /* a URB is submitted (reader or writer thread only) */
    size_t guard;        /* IN, bulk_in: its guard bytes start here in buf, 0: none yet */
    size_t left_off, left_len;   /* IN: bytes of the last transfer not yet handed out */
    struct inbuf ib[2];  /* NCM IN only (bulk_in_view); ib[0].buf NULL otherwise */
    int cur;             /* the buffer the submitted URB fills */
    int timed_out;       /* OUT: the last write had no completion for this many ms (0: it had one) */
    int stuck;           /* OUT: and the controller had stopped (cp_ehci_async_stuck) */
    struct in_log *log;  /* IN: where its transfers are noted, or NULL */
    volatile unsigned *outs; /* OUT: its count of completed writes, or NULL */
    int cached;          /* ib[].view are cached mappings (ocbi before each read) */
    const char *name;
};

static void xfer_cb(struct usbd_urb *urb, struct usbd_pipe *pipe, void *handle)
{
    struct xfer *x = handle;
    (void)urb; (void)pipe;
    pthread_mutex_lock(&x->m);
    x->done = 1;
    pthread_cond_broadcast(&x->c);
    pthread_mutex_unlock(&x->m);
}

/* 1 when the callback came within ms. */
static int xfer_wait(struct xfer *x, int ms)
{
    struct timespec ts;
    int done;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    ts.tv_sec += ms / 1000;
    ts.tv_nsec += (long)(ms % 1000) * 1000000L;
    if (ts.tv_nsec >= 1000000000L) {
        ts.tv_sec++;
        ts.tv_nsec -= 1000000000L;
    }
    pthread_mutex_lock(&x->m);
    while (!x->done && pthread_cond_timedwait(&x->c, &x->m, &ts) == 0)
        ;
    done = x->done;
    pthread_mutex_unlock(&x->m);
    return done;
}

static struct xfer *xfer_open(struct qdev *q, int config, int iface, int alt, uint8_t addr,
                              unsigned mps, const char *name)
{
    struct usbd_desc_node *inode = NULL, *enode;
    usbd_descriptors_t *d = NULL;
    pthread_condattr_t ca;
    struct xfer *x;
    int i;
    if (!usbd_interface_descriptor(q->dev, (_uint8)config, (_uint8)iface, (_uint8)alt, &inode)) {
        LOGE(TAG, "%s: no interface %d alt %d in configuration %d", name, iface, alt, config);
        return NULL;
    }
    for (i = 0; (d = usbd_parse_descriptors(q->dev, inode, USB_DESC_ENDPOINT, i, &enode)) != NULL; i++)
        if (d->endpoint.bEndpointAddress == addr)
            break;
    if (!d) {
        LOGE(TAG, "%s: endpoint %02x not in interface %d alt %d", name, addr, iface, alt);
        return NULL;
    }
    if (!(x = calloc(1, sizeof(*x))))
        return NULL;
    x->name = name;
    x->mps = mps ? mps : 512;
    if (usbd_open_pipe(q->dev, d, &x->pipe) != EOK || !(x->urb = usbd_alloc_urb(NULL))) {
        LOGE(TAG, "%s: cannot open the pipe of endpoint %02x", name, addr);
        if (x->pipe)
            usbd_close_pipe(x->pipe);
        free(x);
        return NULL;
    }
    pthread_condattr_init(&ca);
    pthread_condattr_setclock(&ca, CLOCK_MONOTONIC);
    pthread_cond_init(&x->c, &ca);
    pthread_condattr_destroy(&ca);
    pthread_mutex_init(&x->m, NULL);
    return x;
}

/* Room for n bytes; only while no URB is submitted. */
static int xfer_room(struct xfer *x, size_t n)
{
    uint8_t *b;
    if (n <= x->size)
        return 0;
    if (!(b = usbd_alloc(n)))
        return -1;
    if (x->buf)
        usbd_free(x->buf);
    x->buf = b;
    x->size = n;
    return 0;
}

static int xfer_submit(struct xfer *x, _uint32 flags, size_t len)
{
    int rc;
    pthread_mutex_lock(&x->m);
    x->done = 0;
    pthread_mutex_unlock(&x->m);
    usbd_setup_bulk(x->urb, flags, x->buf, (_uint32)len);
    rc = usbd_io(x->urb, x->pipe, xfer_cb, x, USBD_TIME_INFINITY);
    if (rc != EOK) {
        LOGW(TAG, "%s: usbd_io: %s (%d)", x->name, strerror(rc), rc);
        return -1;
    }
    x->pending = 1;
    return 0;
}

/* After the callback: the byte count, or -1 if the URB did not complete. */
static int xfer_result(struct xfer *x)
{
    _uint32 st = 0, got = 0;
    struct usbd_urb *urb = x->ib[x->cur].urb ? x->ib[x->cur].urb : x->urb;
    x->pending = 0;
    usbd_urb_status(urb, &st, &got);
    if ((st & USBD_URB_STATUS_MASK) != USBD_STATUS_CMP) {
        LOGW(TAG, "%s: URB status 0x%08x", x->name, (unsigned)st);
        return -1;
    }
    return (int)got;
}

/* A bulk IN of got bytes has come in. */
static void in_done(struct xfer *x, int got)
{
    g_last_in = (uint32_t)now_ms();
    if (x->log) {
        in_log_add(x->log, g_last_in, (uint32_t)got);
        if (x->log >= g_in_log && x->log < g_in_log + 2)
            g_in_bytes[x->log - g_in_log] += (uint32_t)got;
    }
}

/* Aborts a submitted URB. 0 if it ended, -1 if it is still out (then x must
 * not be freed: libusbdi may still call back into it). */
static int xfer_cancel(struct xfer *x)
{
    if (!x->pending)
        return 0;
    usbd_abort_pipe(x->pipe);
    if (!xfer_wait(x, ABORT_WAIT_MS)) {
        LOGW(TAG, "%s: transfer did not end after abort", x->name);
        return -1;
    }
    x->pending = 0;
    return 0;
}

/* ---------------- the NCM IN pipe, read in place ----------------
 *
 * libusbdi's memory (usbd_alloc) is mapped PROT_NOCACHE: in libusbdi.so.2's usbdi_memchunk_init the protection
 * gets 0x800 unless MemSmartCache() returns non-zero, and in this build it always returns 0. Every load from it
 * goes to the bus (~40 SH4 cycles a byte), dominating the NCM reader's CPU time.
 *
 * So the reader reads the received bytes through a second, cached mapping of the same physical memory
 * (mem_offset64 + mmap MAP_PHYS without PROT_NOCACHE). After each transfer has completed, and before the first load
 * from it, every 32-byte line of the whole buffer (all the URB could have written, not only what arrived) is
 * ocbi'd through that view: no line of an earlier transfer is left, and the loads fill whole lines. Each buffer
 * starts on a line (checked) and is whole packets long, so no ocbi touches a line shared with other memory.
 *
 * usbd_alloc does not return a 32-byte-aligned address: a request with no fitting pool entry gets
 * alloc_resource(n + 8), one mapping of its own (mmap PROT_NOCACHE, MAP_PHYS | MAP_ANON, or mmap_device_memory
 * of a range reserved with rsrcdbmgr), with an 8-byte header {n + 8, 0} in front so the pointer is page + 8.
 * So each buffer is usbd_alloc'd one line longer and the URB gets the first line inside it (page + 32): whole
 * lines that belong only to this allocation, every ocbi inside it, and usbd_free gets usbd_alloc's own pointer.
 * usbd_setup_bulk converts whatever pointer it is given (flag 0x20000 not set) via usbd_mphys ->
 * usbdi_memchunk_mphys (or libc's mphys when no block starts at the pointer's granule). Either way a pointer
 * inside the allocation converts to its own physical address, and mem_offset64 checks that the 16384 bytes from
 * it are physically contiguous (a failure there means no view, not a refused URB).
 *
 * Only that mapping is ever cached and nothing is written through it, so there is no dirty line to lose or to be
 * written back over later DMA, and SH-4A's synonyms (a 32 KB 4-way OC indexes with VA bit 12) do not arise: the
 * lines are always looked up through the same addresses. Nothing prefetches it (no pref here; QNX 6.3's SH memcpy
 * has none, checked in libc.so.2). sh/cache.h's own __cpu_cache_inval does the same ocbi loop in user code; ocbi
 * counts as a write for the MMU, hence PROT_WRITE.
 *
 * Two buffers: once a transfer has come in, the next is submitted into the other buffer before this one is
 * returned, so the phone can send while the reader parses (still one URB in flight at a time). */
#define OC_LINE 32              /* SH7785 operand cache line */
#define READ_BENCH_BYTES 8192   /* source + copy fit the 32 KB operand cache */

#if defined(__SH4__) && !defined(CP_USBDI_H)
#include <sys/mman.h>
#define IN_ALIAS 1

static void cache_invalidate(const uint8_t *p, size_t len)
{
    uintptr_t a = (uintptr_t)p & ~(uintptr_t)(OC_LINE - 1), end = (uintptr_t)p + len;
    for (; a < end; a += OC_LINE)
        __asm__ __volatile__("ocbi @%0" : : "r"(a) : "memory");
}

/* A cached mapping of the physical memory under buf .. buf + size, or NULL with the reason in why. */
static const uint8_t *map_view(uint8_t *buf, size_t size, struct inbuf *b, char *why, size_t wsize)
{
    off64_t phys;
    size_t contig = 0, page = 4096, delta, len;
    void *p;
    if (mem_offset64(buf, NOFD, size, &phys, &contig) != 0) {
        snprintf(why, wsize, "mem_offset64: %s", strerror(errno));
        return NULL;
    }
    if (contig < size) {
        snprintf(why, wsize, "only %lu of %lu bytes physically contiguous", (unsigned long)contig,
                 (unsigned long)size);
        return NULL;
    }
    delta = (size_t)(phys & (off64_t)(page - 1));
    len = (delta + size + page - 1) & ~(page - 1);
    p = mmap64(NULL, len, PROT_READ | PROT_WRITE, MAP_PHYS | MAP_SHARED, NOFD, phys - (off64_t)delta);
    if (p == MAP_FAILED) {
        snprintf(why, wsize, "mmap of physical 0x%llx: %s", (unsigned long long)phys, strerror(errno));
        return NULL;
    }
    b->map = p;
    b->map_len = len;
    return (const uint8_t *)p + delta;
}

static void unmap_view(struct inbuf *b)
{
    munmap(b->map, b->map_len);
}
#elif defined(CP_NCM_IN_TEST_VIEW)
/* A host test defines these, so the view's bookkeeping (lines, pointers, frees) runs on the host. */
#define IN_ALIAS 1
static void cache_invalidate(const uint8_t *p, size_t len);
static const uint8_t *map_view(uint8_t *buf, size_t size, struct inbuf *b, char *why, size_t wsize);
static void unmap_view(struct inbuf *b);
#else
#define IN_ALIAS 0
static void cache_invalidate(const uint8_t *p, size_t len)
{
    (void)p; (void)len;
}
#endif

#if IN_ALIAS
/* The cached view of b->buf, or NULL with the reason in why. Only on whole lines (in_setup places the buffer so),
 * so no ocbi touches a line shared with other memory. */
static const uint8_t *cached_alias(struct inbuf *b, size_t size, char *why, size_t wsize)
{
    if (((uintptr_t)b->buf | size) & (OC_LINE - 1)) {
        snprintf(why, wsize, "buffer %p + %lu not on %d-byte cache lines", (void *)b->buf, (unsigned long)size,
                 OC_LINE);
        return NULL;
    }
    return map_view(b->buf, size, b, why, wsize);
}
#endif

/* Cycles a byte of memcpy from src (best of 3), x10. invalidate: ocbi src first (a cold read through the cache). */
static unsigned read_cost(uint8_t *tmp, const uint8_t *src, size_t len, int invalidate)
{
    uint64_t best = ~(uint64_t)0;
    int r;
    for (r = 0; r < 3; r++) {
        uint64_t t0, t1;
        if (invalidate)
            cache_invalidate(src, len);
        t0 = cp_cycles_ns();
        memcpy(tmp, src, len);
        t1 = cp_cycles_ns();
        if (t1 - t0 < best)
            best = t1 - t0;
    }
    return cp_cycles_per_byte_x10(best, len);
}

static void in_free(struct xfer *x)
{
    int i;
    if (x->ib[1].urb)
        usbd_free_urb(x->ib[1].urb);
    for (i = 0; i < 2; i++) {
#if IN_ALIAS
        if (x->ib[i].map)
            unmap_view(&x->ib[i]);
#endif
        if (x->ib[i].mem) {
            guard_del(x->ib[i].buf + x->size);
            usbd_free(x->ib[i].mem);
        }
        memset(&x->ib[i], 0, sizeof(x->ib[i]));
    }
    x->buf = NULL;
    x->size = 0;
}

/* Both buffers of size bytes and how they are read; logs which and what reading each way costs. *mode: for the
 * timing line. Only before the first submit. */
static int in_setup(struct xfer *x, size_t size, const char **mode)
{
    char why[96] = "not an SH4 build";
    uint8_t *tmp;
    int i;
    x->size = size;
    for (i = 0; i < 2; i++) {
        /* One line more than needed: the buffer starts at the first line inside (usbd_alloc gives page + 8). And the
         * guard bytes: whole lines after the buffer's, never read through the view. */
        if (!(x->ib[i].mem = usbd_alloc(size + OC_LINE + IN_GUARD))) {
            LOGE(TAG, "%s: usbd_alloc(%lu) failed", x->name, (unsigned long)(size + OC_LINE + IN_GUARD));
            in_free(x);
            return -1;
        }
        x->ib[i].buf = (uint8_t *)(((uintptr_t)x->ib[i].mem + OC_LINE - 1) & ~(uintptr_t)(OC_LINE - 1));
        x->ib[i].view = x->ib[i].buf;
        guard_add(x->ib[i].buf + size, x->name, i, size);
    }
    x->cached = 0;
#if IN_ALIAS
    {
        const uint8_t *v0 = cached_alias(&x->ib[0], size, why, sizeof(why));
        const uint8_t *v1 = v0 ? cached_alias(&x->ib[1], size, why, sizeof(why)) : NULL;
        if (v0 && v1) {
            x->ib[0].view = v0;
            x->ib[1].view = v1;
            x->cached = 1;
        }
    }
#endif
    x->cur = 0;
    x->buf = x->ib[0].buf;
    /* One pre-configured URB per 16 KB buffer: usbd_setup_bulk calls usbd_mphys -> libc mphys
     * (MsgSendnc to procnto) on buffers > 8 KB, while usbd_io and completion preserve the setup
     * fields, so setting up each URB once avoids a procnto round-trip on every bulk IN. */
    if ((x->ib[1].urb = usbd_alloc_urb(NULL)) != NULL) {
        x->ib[0].urb = x->urb;
        usbd_setup_bulk(x->ib[0].urb, URB_DIR_IN | URB_SHORT_XFER_OK, x->ib[0].buf, (_uint32)size);
        usbd_setup_bulk(x->ib[1].urb, URB_DIR_IN | URB_SHORT_XFER_OK, x->ib[1].buf, (_uint32)size);
    }
    *mode = x->cached ? "cached view" : "UNCACHED (no cached view)";
    if (!x->cached)
        LOGE(TAG, "%s: no cached view of libusbdi's buffer (%s): reading it uncached, ~40 cycles a byte", x->name,
             why);
    if ((tmp = malloc(READ_BENCH_BYTES))) {
        size_t n = size < READ_BENCH_BYTES ? size : READ_BENCH_BYTES;
        unsigned unc = read_cost(tmp, x->ib[0].buf, n, 0);
        unsigned cold = x->cached ? read_cost(tmp, x->ib[0].view, n, 1) : 0;
        unsigned warm = x->cached ? read_cost(tmp, x->ib[0].view, n, 0) : 0;
        free(tmp);
        LOGI(TAG, "%s: 2 x %lu bytes at %p, %p (usbd_alloc's + %u, + %u), read through %s; memcpy of %lu bytes "
                  "(best of 3): libusbdi's mapping %u.%u cyc/B, cached view after ocbi %u.%u cyc/B, cached view warm "
                  "%u.%u cyc/B", x->name, (unsigned long)size, (void *)x->ib[0].buf, (void *)x->ib[1].buf,
             (unsigned)(x->ib[0].buf - x->ib[0].mem), (unsigned)(x->ib[1].buf - x->ib[1].mem), *mode,
             (unsigned long)n, unc / 10, unc % 10, cold / 10, cold % 10, warm / 10, warm % 10);
    }
    return 0;
}

static int in_submit(struct xfer *x)
{
    struct usbd_urb *urb = x->ib[x->cur].urb;
    in_mark(x->ib[x->cur].buf + x->size, 1);
    if (urb) {
        int rc;
        pthread_mutex_lock(&x->m);
        x->done = 0;
        pthread_mutex_unlock(&x->m);
        rc = usbd_io(urb, x->pipe, xfer_cb, x, USBD_TIME_INFINITY);
        if (rc != EOK) {
            LOGW(TAG, "%s: usbd_io: %s (%d)", x->name, strerror(rc), rc);
            return -1;
        }
        x->pending = 1;
        return 0;
    }
    return xfer_submit(x, URB_DIR_IN | URB_SHORT_XFER_OK, x->size);
}

/* One transfer of up to cap bytes (rounded up to whole packets), read in place: *data until the next call. The
 * count, 0 on timeout (the URB stays submitted), -1 on error. With a larger cap than before new buffers, once the
 * transfer that is out has come. */
static int bulk_in_view(struct xfer *x, size_t cap, const uint8_t **data, const char **mode, int timeout_ms)
{
    size_t size = (cap + x->mps - 1) / x->mps * x->mps;
    int got, i;
    if (!cap)
        return 0;
    if (x->ib[0].buf && size > x->size && !x->pending)
        in_free(x);
    if (!x->ib[0].buf && in_setup(x, size, mode) != 0)
        return -1;
    if (!x->pending && in_submit(x) != 0)
        return -1;
    if (!xfer_wait(x, timeout_ms > 0 ? timeout_ms : 1))
        return 0;
    if ((got = xfer_result(x)) < 0)
        return -1;
    in_done(x, got);
    i = x->cur;
    guard_look(x->ib[i].buf + x->size);
    x->cur ^= 1;
    x->buf = x->ib[x->cur].buf;
    /* A refused submit is logged; the next call submits again. */
    if (size <= x->size)
        (void)in_submit(x);
    if (x->cached)
        cache_invalidate(x->ib[i].view, x->size);   /* all the URB could write; 512 ocbi, ~1 us */
    *data = x->ib[i].view;
    return got;
}

static void xfer_close(struct xfer *x)
{
    if (!x)
        return;
    if (xfer_cancel(x) != 0) {
        LOGW(TAG, "%s: leaving the transfer allocated (a late callback would use it)", x->name);
        return;
    }
    usbd_close_pipe(x->pipe);
    usbd_free_urb(x->urb);
    if (x->ib[0].buf) {
        in_free(x);
    } else if (x->buf) {
        if (x->guard)
            guard_del(x->buf + x->guard);
        usbd_free(x->buf);
    }
    pthread_cond_destroy(&x->c);
    pthread_mutex_destroy(&x->m);
    free(x);
}

static int in_quiet(int ms)
{
    return (uint32_t)now_ms() - g_last_in >= (uint32_t)ms;
}

/* For cp_ehci_fast_unwedge(): 1 = a transfer has completed since, -1 = the phone is gone or x's write ended with an
 * error, 0 = neither. */
struct unstick_look {
    struct qdev *q;
    struct xfer *x;
    uint32_t in0, out0;
};

static int unstick_moved(void *user)
{
    struct unstick_look *l = user;
    _uint32 st = 0, got = 0;
    int done;
    if (l->q->gone)
        return -1;
    if (g_last_in != l->in0 || g_last_out != l->out0)
        return 1;
    pthread_mutex_lock(&l->x->m);
    done = l->x->done;
    pthread_mutex_unlock(&l->x->m);
    if (!done)
        return 0;
    usbd_urb_status(l->x->urb, &st, &got);
    return (st & USBD_URB_STATUS_MASK) == USBD_STATUS_CMP ? 1 : -1;
}

/* q's controller was seen stopped while x's write was out; n: g_unstick_n before that look. 1 = data moves again (or
 * the write is done), 0 = no: the link is dead. Both writers may come at once: one gets the controller going
 * (cp_ehci_fast_unwedge), the other waits for the outcome. Its write stays submitted throughout, as do the readers'. */
static int unstick(struct qdev *q, struct xfer *x, unsigned n)
{
    uint32_t in0 = g_last_in, out0 = g_last_out;
    int64_t t0;
    int nth, rc, el = 0, ok = 0, ended = 0, again, in_ms = -1, out_ms = -1;
    const int quick = g_quick_use;
    const int move_ms = quick ? QUICK_MOVE_MS : UNSTICK_MOVE_MS;
    struct unstick_look look;
    pthread_mutex_lock(&g_mx);
    if (g_unstick_on || g_unstick_n != n) {
        while (g_unstick_on && !q->gone) {
            pthread_mutex_unlock(&g_mx);
            if (xfer_wait(x, 50))
                return 1;
            pthread_mutex_lock(&g_mx);
        }
        ok = !g_unstick_on && g_unstick_ok && !q->gone;
        pthread_mutex_unlock(&g_mx);
        return ok;
    }
    again = q->unsticks && now_ms() - q->unstick_end < UNSTICK_AGAIN_MS;
    nth = q->unsticks + 1;
    if (again || nth > UNSTICK_MAX || q->gone) {
        pthread_mutex_unlock(&g_mx);
        cp_hangrec_open();
        cp_hangrec(CP_LOG_WARN, TAG, "%s: the controller has stopped, not reset within the session: %s", x->name,
                   again ? "the last time was only just before" : "too often in this session");
        return 0;
    }
    q->unsticks = nth;
    g_hangs++;
    g_unstick_on = 1;
    pthread_mutex_unlock(&g_mx);

    cp_hangrec_open();
    cp_hangrec(CP_LOG_WARN, TAG, "USB hangs (%s): the controller has stopped running its queues. Attempt %d of %d in "
                                 "this session to get it going", x->name, nth, UNSTICK_MAX);
    hang_evidence("at the hang", 1);
    look.q = q;
    look.x = x;
    look.in0 = in0;
    look.out0 = out0;
    t0 = now_ms();
    pthread_mutex_lock(&g_mx);
    g_unstick_at = t0;
    if (quick) {                         /* before the reset: the phone's removal may be told before it returns */
        g_quick = QUICK_RESET;
        g_quick_at = t0;
        g_dead_inst = q->inst;
        g_quick_removals = g_removals;
    }
    pthread_mutex_unlock(&g_mx);
    if (quick)
        rec_start(t0);
    rc = cp_ehci_fast_unwedge(quick, unstick_moved, &look);
    if (quick && rc == 1) {
        cp_usb_qnx_mark(USB_REC_RESET);
    } else if (quick) {
        pthread_mutex_lock(&g_mx);
        g_quick = QUICK_FAILED;          /* all goes on as without it, also if the phone has left by itself */
        pthread_mutex_unlock(&g_mx);
        if (!q->gone)
            rec_by(rc == 0 ? "the port's power (quick: the light reset did not get the controller going)"
                           : "the port's power (quick: no light reset, see the EHCI: line)");
    }
    if (rc != 1) {
        cp_hangrec(CP_LOG_ERROR, TAG, "the controller %s%s", rc == 0 ? "does not get going" : "was left alone",
                   q->gone ? ": the iPhone is gone" : ": on to the recovery by the port");
    } else {
        for (;;) {
            _uint32 st = 0, got = 0;
            if (ended)
                sleep_ms(5);
            else if ((ended = xfer_wait(x, 5)) != 0) {
                usbd_urb_status(x->urb, &st, &got);
                if ((st & USBD_URB_STATUS_MASK) == USBD_STATUS_CMP)
                    out_ms = (int)(now_ms() - t0);
            }
            el = (int)(now_ms() - t0);
            if (in_ms < 0 && g_last_in != in0)
                in_ms = (int)(g_last_in - (uint32_t)t0);
            if (out_ms < 0 && g_last_out != out0)
                out_ms = (int)(g_last_out - (uint32_t)t0);
            if (q->gone || (in_ms >= 0 && out_ms >= 0) || el >= move_ms)
                break;
            if (ended && out_ms < 0)
                break;                   /* with an error */
            if (el >= (in_ms > out_ms ? in_ms : out_ms) + UNSTICK_BOTH_MS && (in_ms >= 0 || out_ms >= 0))
                break;
        }
        ok = (in_ms >= 0 || out_ms >= 0) && !q->gone;
        if (quick && ok) {               /* the session goes on: no recovery */
            pthread_mutex_lock(&g_mx);
            g_quick = QUICK_NONE;
            pthread_mutex_unlock(&g_mx);
            pthread_mutex_lock(&g_rec_lock);
            memset(&g_rec, 0, sizeof(g_rec));
            pthread_mutex_unlock(&g_rec_lock);
        }
        /* -1: none by then. */
        cp_hangrec(ok ? CP_LOG_WARN : CP_LOG_ERROR, TAG, "%s %d ms after it: first bulk IN after %d ms, first bulk OUT after "
                                                         "%d ms%s", ok ? "USB moves again" : "USB does not move", el,
                   in_ms, out_ms, ok ? ": the session goes on" : q->gone ? ": the iPhone is gone"
                                     : ended ? ": the write ended with an error" : ": on to the recovery by the port");
    }
    if (ok || ended || q->gone)
        cp_hangrec_close();              /* else link_dead() goes on with it */
    pthread_mutex_lock(&g_mx);
    q->unstick_end = now_ms();
    g_unstick_ok = ok;
    g_moved += ok != 0;
    g_unstick_n++;
    g_unstick_on = 0;
    pthread_mutex_unlock(&g_mx);
    return ok || (ended && !q->gone);    /* a write that ended is its caller's to judge */
}

/* Waits for a write: 1 when it is done, 0 (with x->timed_out and x->stuck) when it has to be given up: after
 * OUT_TIMEOUT_MS, or earlier once the phone is gone or the controller is seen to have stopped and unstick() did not
 * help. */
static int out_wait(struct qdev *q, struct xfer *x)
{
    int64_t t0 = now_ms();
    int before = 0;
    if (xfer_wait(x, OUT_LOOK_MS))
        return 1;
    while (!q->gone) {
        int ms = (int)(now_ms() - t0), stood = ms - before >= OUT_STOOD_MS, sure;
        unsigned n;
        if (ms >= OUT_TIMEOUT_MS && !stood)
            break;
        before = ms;
        /* This process stood still: the write may be done and not told yet, and what came in, too. */
        if (stood && xfer_wait(x, OUT_AGAIN_MS))
            return 1;
        sure = ms >= OUT_SURE_MS && in_quiet(OUT_SURE_MS - 500);
        pthread_mutex_lock(&g_mx);
        n = g_unstick_n;
        pthread_mutex_unlock(&g_mx);
        if (in_quiet(OUT_LOOK_MS) &&
            (cp_ehci_async_stuck(1) == 1 || (sure && cp_ehci_async_stuck(0) == 1))) {
            if (!unstick(q, x, n)) {
                x->stuck = 1;
                break;
            }
            t0 = now_ms();               /* the write's time starts again: UNSTICK_MAX times at most */
            before = 0;
        }
        if (xfer_wait(x, OUT_AGAIN_MS))
            return 1;
    }
    x->timed_out = (int)(now_ms() - t0);
    return 0;
}

/* The first write UNSTICK_REMOVED_MS after the controller was got going: the phone is still there. */
static void unstick_told(void)
{
    int told = 0;
    pthread_mutex_lock(&g_mx);
    if (g_unstick_at && !g_unstick_on && now_ms() - g_unstick_at >= UNSTICK_REMOVED_MS) {
        g_unstick_at = 0;
        told = 1;
    }
    pthread_mutex_unlock(&g_mx);
    if (told) {
        cp_hangrec_open();
        cp_hangrec(CP_LOG_WARN, TAG, "no removal in %d s since the controller was got going", UNSTICK_REMOVED_MS / 1000);
        cp_hangrec_close();
    }
}

/* For stalled_ms(): a write goes out (1), is done or was not taken (0), ended with an error (-1). */
static void out_note(struct xfer *x, int what)
{
    int64_t now = now_ms(), *since;
    if (!x->outs)
        return;
    since = &g_out_since[x->outs - g_outs];
    pthread_mutex_lock(&g_mx);
    if (what < 0 && *since && now - *since >= STALL_MS)
        g_stalled_at = now;
    *since = what > 0 ? now : 0;
    pthread_mutex_unlock(&g_mx);
}

/* All len bytes in one transfer, then a zero-length packet if len fills whole
 * packets. 0 or -1. */
static int bulk_out(struct qdev *q, struct xfer *x, const uint8_t *data, size_t len)
{
    int got, pass;
    if (x->pending)            /* a timed-out write that would not abort */
        return -1;
    if (xfer_room(x, len ? len : 1) != 0)
        return -1;
    memcpy(x->buf, data, len);
    for (pass = 0; pass < 2; pass++) {
        size_t n = pass ? 0 : len;
        if (pass && (len == 0 || len % x->mps != 0))
            break;
        out_note(x, 1);
        if (xfer_submit(x, URB_DIR_OUT, n) != 0) {
            out_note(x, 0);
            return -1;
        }
        if (!out_wait(q, x)) {
            LOGW(TAG, "%s: no completion in %d ms (%s)", x->name, x->timed_out,
                 x->stuck ? "controller stopped" : "phone not reading");
            xfer_cancel(x);
            out_note(x, -1);
            return -1;
        }
        got = xfer_result(x);
        out_note(x, got < 0 ? -1 : 0);
        if (got < 0 || (size_t)got != n) {
            if (got >= 0)
                LOGW(TAG, "%s: %d of %lu bytes", x->name, got, (unsigned long)n);
            return -1;
        }
        g_last_out = (uint32_t)now_ms();
        if (x->outs) {
            ++*x->outs;
            g_out_bytes[x->outs - g_outs] += (uint32_t)n;
        }
    }
    unstick_told();
    return 0;
}

/* bulk_out() for the phone q. A write that hung while nothing came in either: the link is dead. While data still
 * comes in, only this pipe is stuck (the phone does not read it). */
static int phone_out(struct qdev *q, struct xfer *x, const uint8_t *data, size_t len)
{
    int rc;
    x->timed_out = x->stuck = 0;
    rc = bulk_out(q, x, data, len);
    if (rc != 0 && x->timed_out && !q->gone && in_quiet(x->stuck ? OUT_LOOK_MS : x->timed_out - 500))
        link_dead(q, x->name, x->timed_out, x->stuck);
    else if (rc != 0 && x->stuck && !g_dead)
        cp_hangrec_close();              /* unstick()'s; with g_dead the other writer's link_dead() ends it */
    return rc;
}

/* One transfer of up to cap bytes: the count, 0 on timeout, -1 on error. The
 * URB stays submitted after a timeout and is waited for by the next call. */
static int bulk_in(struct xfer *x, uint8_t *out, size_t cap, int timeout_ms)
{
    int got;
    size_t n;
    if (!cap)
        return 0;
    if (x->left_len) {
        n = x->left_len < cap ? x->left_len : cap;
        memcpy(out, x->buf + x->left_off, n);
        x->left_off += n;
        x->left_len -= n;
        return (int)n;
    }
    if (!x->pending) {
        /* Whole packets (rounded up into our own buffer), so a full packet
         * never overruns the request and a transfer of cap bytes is never
         * split; anything past cap is handed out by the next call. */
        size_t req = (cap + x->mps - 1) / x->mps * x->mps;
        if (x->guard != req) {
            if (x->guard)
                guard_del(x->buf + x->guard);
            x->guard = 0;
            if (xfer_room(x, req + IN_GUARD) != 0)
                return -1;
            x->guard = req;
            guard_add(x->buf + req, x->name, 0, req);
        }
        in_mark(x->buf + req, 1);
        if (xfer_submit(x, URB_DIR_IN | URB_SHORT_XFER_OK, req) != 0)
            return -1;
    }
    if (!xfer_wait(x, timeout_ms > 0 ? timeout_ms : 1))
        return 0;
    if ((got = xfer_result(x)) < 0)
        return -1;
    in_done(x, got);
    guard_look(x->buf + x->guard);
    n = (size_t)got < cap ? (size_t)got : cap;
    memcpy(out, x->buf, n);
    if ((size_t)got > n) {
        x->left_off = n;
        x->left_len = (size_t)got - n;
    }
    return (int)n;
}

/* ---------------- descriptors ---------------- */

struct ep {
    uint8_t addr;
    uint16_t mps;
};

/* What one configuration offers. */
struct cfg_info {
    int value;                    /* bConfigurationValue */
    int interfaces;               /* interface descriptors seen */
    int mux_if;
    struct ep mux_in, mux_out;
    int ncm_comm, ncm_data, ncm_alt;
    struct ep ncm_in, ncm_out;
    struct ep ncm_notify;         /* the communication interface's interrupt IN */
    int mac_index;                /* iMACAddress */
    uint16_t max_segment;         /* wMaxSegmentSize */
};

static int has_mux(const struct cfg_info *f)
{
    return f->mux_if >= 0 && f->mux_in.addr && f->mux_out.addr;
}

static int has_ncm(const struct cfg_info *f)
{
    return f->ncm_comm >= 0 && f->ncm_alt >= 0 && f->ncm_in.addr && f->ncm_out.addr;
}

static void take_bulk(const uint8_t *d, struct ep *in, struct ep *out)
{
    struct ep e;
    if ((d[3] & 3) != USB_ATTRIB_BULK)
        return;
    e.addr = d[2];
    e.mps = (uint16_t)(d[4] | d[5] << 8);
    if (e.addr & USB_ENDPOINT_IN) {
        if (!in->addr)
            *in = e;
    } else if (!out->addr) {
        *out = e;
    }
}

/* Parses a configuration as it comes on the wire: the usbmux interface
 * (FF/FE/02) and the first CDC NCM function (communication 02/0D, its Union
 * and Ethernet Networking functional descriptors, and the data interface's
 * first alternate setting with a bulk pair). */
static void parse_config(const uint8_t *b, size_t len, struct cfg_info *f)
{
    enum { OTHER, MUX, COMM, DATA } kind = OTHER;
    size_t i;
    int cur_if = -1, cur_alt = -1, pass;
    struct ep din, dout;
    memset(f, 0, sizeof(*f));
    f->mux_if = f->ncm_comm = f->ncm_data = f->ncm_alt = f->mac_index = -1;
    for (pass = 0; pass < 2; pass++) {
        memset(&din, 0, sizeof(din));
        memset(&dout, 0, sizeof(dout));
        kind = OTHER;
        for (i = 0; i + 2 <= len; i += b[i]) {
            const uint8_t *d = b + i;
            uint8_t l = d[0], t = d[1];
            if (l < 2 || i + l > len)
                break;
            if (t == USB_DESC_CONFIGURATION && l >= 9) {
                f->value = d[5];
            } else if (t == USB_DESC_INTERFACE && l >= 9) {
                if (pass == 0)
                    f->interfaces++;
                if (pass == 1 && kind == DATA && din.addr && dout.addr && f->ncm_alt < 0) {
                    f->ncm_alt = cur_alt;
                    f->ncm_in = din;
                    f->ncm_out = dout;
                }
                cur_if = d[2];
                cur_alt = d[3];
                memset(&din, 0, sizeof(din));
                memset(&dout, 0, sizeof(dout));
                kind = OTHER;
                if (pass == 0 && d[5] == 0xff && d[6] == 0xfe && d[7] == 0x02 && cur_alt == 0 &&
                    f->mux_if < 0) {
                    f->mux_if = cur_if;
                    kind = MUX;
                } else if (pass == 0 && d[5] == USB_CLASS_COMM && d[6] == 0x0d && f->ncm_comm < 0) {
                    f->ncm_comm = cur_if;
                    kind = COMM;
                } else if (pass == 1 && d[5] == 0x0a && cur_if == f->ncm_data) {
                    kind = DATA;
                }
            } else if (t == USB_DESC_ENDPOINT && l >= 7) {
                if (kind == MUX)
                    take_bulk(d, &f->mux_in, &f->mux_out);
                else if (kind == COMM && (d[3] & 3) == USB_ATTRIB_INTERRUPT &&
                         (d[2] & USB_ENDPOINT_IN) && !f->ncm_notify.addr) {
                    f->ncm_notify.addr = d[2];
                    f->ncm_notify.mps = (uint16_t)(d[4] | d[5] << 8);
                }
                else if (kind == DATA)
                    take_bulk(d, &din, &dout);
            } else if (t == 0x24 && kind == COMM && l >= 3) {    /* CS_INTERFACE */
                if (d[2] == 0x06 && l >= 5 && f->ncm_data < 0)  /* Union */
                    f->ncm_data = d[4];
                else if (d[2] == 0x0f && l >= 13) {              /* Ethernet Networking */
                    f->mac_index = d[3];
                    f->max_segment = (uint16_t)(d[8] | d[9] << 8);
                }
            }
        }
        if (pass == 1 && kind == DATA && din.addr && dout.addr && f->ncm_alt < 0) {
            f->ncm_alt = cur_alt;
            f->ncm_in = din;
            f->ncm_out = dout;
        }
        if (pass == 0) {
            if (f->ncm_comm < 0)
                break;
            if (f->ncm_data < 0)
                f->ncm_data = f->ncm_comm + 1;
        }
    }
}

/* Configuration index idx as on the wire, from GET_DESCRIPTOR. */
static int read_config_raw(struct qdev *q, int idx, uint8_t *buf, size_t cap, size_t *len)
{
    int rc;
    memset(buf, 0, cap);
    rc = usbd_descriptor(q->dev, 0, USB_DESC_CONFIGURATION, USB_TYPE_STANDARD | USB_RECIPIENT_DEVICE,
                         (_uint8)idx, 0, buf, cap);
    if (rc != EOK) {
        LOGD(TAG, "usbd_descriptor(configuration %d): %s (%d)", idx, strerror(rc), rc);
        return rc == ENODEV ? ENODEV : -1;
    }
    if (buf[1] != USB_DESC_CONFIGURATION || buf[0] < 9)
        return -1;
    *len = (size_t)(buf[2] | buf[3] << 8);
    if (*len > cap)
        *len = cap;
    return 0;
}

/* Fallback: the same bytes rebuilt from libusbdi's descriptor tree for the
 * configuration with value cfg. Class-specific descriptors are taken from
 * under each interface node, which is where the DDK says they are put. */
static int read_config_tree(struct qdev *q, int cfg, uint8_t *b, size_t cap, size_t *len)
{
    struct usbd_desc_node *cnode = NULL, *inode, *n;
    usbd_descriptors_t *d;
    usbd_configuration_descriptor_t *cd;
    size_t o = 0;
    int k, e;
    if (!(cd = usbd_configuration_descriptor(q->dev, (_uint8)cfg, &cnode)) || cap < 9)
        return -1;
    b[0] = 9; b[1] = USB_DESC_CONFIGURATION; b[2] = b[3] = 0; b[4] = cd->bNumInterfaces;
    b[5] = cd->bConfigurationValue; b[6] = cd->iConfiguration; b[7] = cd->bmAttributes;
    b[8] = cd->MaxPower;
    o = 9;
    for (k = 0; (d = usbd_parse_descriptors(q->dev, cnode, USB_DESC_INTERFACE, k, &inode)) != NULL; k++) {
        const usbd_interface_descriptor_t *id = &d->interface;
        if (o + 9 > cap)
            break;
        b[o] = 9; b[o + 1] = USB_DESC_INTERFACE; b[o + 2] = id->bInterfaceNumber;
        b[o + 3] = id->bAlternateSetting; b[o + 4] = id->bNumEndpoints; b[o + 5] = id->bInterfaceClass;
        b[o + 6] = id->bInterfaceSubClass; b[o + 7] = id->bInterfaceProtocol; b[o + 8] = id->iInterface;
        o += 9;
        for (e = 0; (d = usbd_parse_descriptors(q->dev, inode, 0x24, e, &n)) != NULL; e++) {
            const uint8_t *raw = (const uint8_t *)d;
            if (raw[0] < 3 || o + raw[0] > cap)
                break;
            memcpy(b + o, raw, raw[0]);
            o += raw[0];
        }
        for (e = 0; (d = usbd_parse_descriptors(q->dev, inode, USB_DESC_ENDPOINT, e, &n)) != NULL; e++) {
            const usbd_endpoint_descriptor_t *ed = &d->endpoint;
            if (o + 7 > cap)
                break;
            b[o] = 7; b[o + 1] = USB_DESC_ENDPOINT; b[o + 2] = ed->bEndpointAddress;
            b[o + 3] = ed->bmAttributes; b[o + 4] = (uint8_t)(ed->wMaxPacketSize & 0xff);
            b[o + 5] = (uint8_t)(ed->wMaxPacketSize >> 8); b[o + 6] = ed->bInterval;
            o += 7;
        }
    }
    b[2] = (uint8_t)(o & 0xff);
    b[3] = (uint8_t)(o >> 8);
    *len = o;
    return 0;
}

/* The highest configuration with usbmux and CDC NCM (usbmuxd's choice and the
 * Linux backend's). best->value 0 if none. Returns ENODEV, with best->value 0, when
 * a descriptor read says the device is gone: the descriptor tree libusbdi kept from
 * the enumeration still reads then, and switching to a configuration found in it
 * reports success but changes nothing. 0 otherwise. */
static int scan_configs(struct qdev *q, int count, struct cfg_info *best)
{
    uint8_t *buf = usbd_alloc(CFG_BUF);
    int i;
    memset(best, 0, sizeof(*best));
    if (!buf) {
        LOGE(TAG, "no memory for descriptors");
        return 0;
    }
    for (i = 0; i < count; i++) {
        struct cfg_info f;
        size_t len = 0;
        const char *how = "descriptor";
        int rc = read_config_raw(q, i, buf, CFG_BUF, &len), raw = rc == 0;
        if (rc == ENODEV) {
            memset(best, 0, sizeof(*best));
            usbd_free(buf);
            return ENODEV;
        }
        if (raw) {
            parse_config(buf, len, &f);
            /* Only the 9-byte header came back: use the tree instead. */
            if (f.interfaces == 0 && buf[4] > 0)
                raw = 0;
        }
        if (!raw) {
            how = "tree";
            if (read_config_tree(q, i + 1, buf, CFG_BUF, &len) != 0) {
                LOGW(TAG, "configuration index %d: cannot read its descriptors", i);
                continue;
            }
            parse_config(buf, len, &f);
        }
        LOGI(TAG, "configuration %d (%s, %lu bytes): usbmux %s, NCM %s (comm %d data %d alt %d, "
                  "max segment %u)", f.value, how, (unsigned long)len,
             has_mux(&f) ? "yes" : "no", has_ncm(&f) ? "yes" : "no", f.ncm_comm, f.ncm_data,
             f.ncm_alt, (unsigned)f.max_segment);
        if (has_mux(&f) && has_ncm(&f) && f.value > best->value)
            *best = f;
    }
    usbd_free(buf);
    return 0;
}

static void get_string(struct qdev *q, int index, char *out, size_t size)
{
    char *s;
    out[0] = 0;
    if (index <= 0)
        return;
    pthread_mutex_lock(&g_str_lock);
    s = usbd_string(q->dev, (_uint8)index, 0);
    if (s)
        snprintf(out, size, "%s", s);
    pthread_mutex_unlock(&g_str_lock);
}

static int parse_mac(const char *s, uint8_t mac[6])
{
    int i;
    for (i = 0; i < 12; i++) {
        char c = s[i];
        int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10
              : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (v < 0)
            return -1;
        mac[i / 2] = (uint8_t)(i % 2 ? mac[i / 2] | v : v << 4);
    }
    return 0;
}

/* ---------------- cp_usb ---------------- */

struct qusb {
    struct cp_usb base;
    struct qdev *q;                   /* the phone (control, gone) */
    struct qdev *mq;                  /* the usbmux interface's attachment (its pipes) */
    struct xfer *in, *out;
};

static int u_write(struct cp_usb *b, const uint8_t *buf, size_t len)
{
    struct qusb *u = (struct qusb *)b;
    if (u->q->gone)
        return -1;
    return phone_out(u->q, u->out, buf, len);
}

static int u_read(struct cp_usb *b, uint8_t *buf, size_t cap, int timeout_ms)
{
    struct qusb *u = (struct qusb *)b;
    int n;
    if (u->q->gone)
        return -1;
    n = bulk_in(u->in, buf, cap, timeout_ms);
    return n == 0 && u->q->gone ? -1 : n;
}

static void u_free(struct cp_usb *b)
{
    struct qusb *u = (struct qusb *)b;
    xfer_close(u->in);
    xfer_close(u->out);
    cp_ohci_rest(0);                     /* before any recovery: the port's or io-usb's */
    if (u->mq)
        q_put(u->mq);
    q_put(u->q);
    free(u);
}

/* ---------------- the quick recovery ---------------- */

/* Is the phone of the hang listed? 1: again, -1: still as it hung, 0: no. A phone that comes back is in configuration 1. */
static int quick_look(void)
{
    int i, rc = 0;
    pthread_mutex_lock(&g_mx);
    for (i = 0; i < g_ninst && rc != 1; i++)
        if (g_inst[i].path == g_dead_inst.path)
            rc = g_removals != g_quick_removals || g_inst[i].config != g_dead_inst.config ? 1 : -1;
    pthread_mutex_unlock(&g_mx);
    return rc;
}

/* The listed phone in its CarPlay mode, attached so that no other client of io-usb takes it, and in *in how it is listed. As
 * cp_usb_qnx_open() does it, which goes on from there. NULL: that open sees to it all; with *why set: the phone does not answer. */
static struct qdev *quick_phone(usbd_device_instance_t *in, const char **why)
{
    int64_t until = now_ms() + QUICK_BUSY_MS;
    int asked = 0;
    for (;;) {
        struct qdev *q;
        struct usbd_desc_node *node;
        usbd_device_descriptor_t *dd;
        struct cfg_info best;
        uint8_t mode[4] = {0, 0, 0, 0}, answer = 0;
        int err = 0, has_mode, rc;
        unsigned removals;
        if (!pick_phone(in, NULL) || !(q = q_attach(in, &err))) {
            if (now_ms() >= until) {
                LOGI(TAG, "quick recovery: the iPhone is %s: left to the next session", err ? "held by another driver" : "gone again");
                return NULL;
            }
            sleep_ms(2 * QUICK_TICK_MS);
            continue;
        }
        dd = usbd_device_descriptor(q->dev, &node);
        memset(&best, 0, sizeof(best));
        if (!dd || scan_configs(q, dd->bNumConfigurations, &best) == ENODEV) {
            q_put(q);
            if (now_ms() >= until) {
                *why = "its descriptors cannot be read";
                return NULL;
            }
            sleep_ms(4 * QUICK_TICK_MS);
            continue;
        }
        if (best.value > 0 || asked)
            return q;
        pthread_mutex_lock(&g_mx);
        removals = g_removals;
        pthread_mutex_unlock(&g_mx);
        has_mode = q_control(q, 0xc0, CP_USB_GET_MODE, 0, 0, mode, 4, 1000) == 4;
        rc = q_control(q, 0xc0, CP_USB_SET_MODE, 0, CP_USB_MODE_CARPLAY, &answer, 1, 1000);
        q_put(q);
        LOGI(TAG, "quick recovery: iPhone mode %u:%u:%u:%u, asked to re-enumerate for CarPlay (answer %d, 0x%02x)", mode[0], mode[1],
             mode[2], mode[3], rc, answer);
        if (!has_mode && rc != 1) {
            *why = "the iPhone does not answer";
            return NULL;
        }
        asked = 1;
        for (until = now_ms() + QUICK_MODE_MS; ; sleep_ms(QUICK_TICK_MS)) {
            int back;
            pthread_mutex_lock(&g_mx);
            back = g_removals != removals && g_ninst > 0;
            pthread_mutex_unlock(&g_mx);
            if (back)
                break;
            if (now_ms() >= until) {
                LOGW(TAG, "quick recovery: the iPhone is not back %d ms after the CarPlay mode request: left to the next session",
                     QUICK_MODE_MS);
                return NULL;
            }
        }
        sleep_ms(QUICK_TICK_MS);         /* all of it listed */
        until = now_ms() + QUICK_BUSY_MS;
    }
}

/* The quick recovery, while the hung session and its picture are still being closed. The controller runs again since its light
 * reset; the phone does not answer any more, leaves the bus and comes back, all by itself. Nothing else is needed: no power
 * off, and none of the 3 s for which BMW's driver waits on a controller that stands still. The change to the CarPlay mode is
 * made here, too, and the phone held until the next session wants it. If it does not come back: the port's power, as without
 * all this. */
static void *quick_main(void *arg)
{
    usbd_device_instance_t in;
    struct qdev *q = NULL;
    const char *why = NULL;
    int64_t at = g_quick_at, began;
    int conn = conn_get() == 0, look = 0;
    char by[100];
    (void)arg;
    began = now_ms();                    /* usbd_connect() waits for a driver that is busy: what it lists counts, however late */
    if (!conn)
        why = "io-usb cannot be reached";
    while (!why && (look = quick_look()) != 1) {
        int64_t now = now_ms();
        if (look < 0 && now >= at + QUICK_LEAVE_MS && now >= began + 4 * QUICK_TICK_MS)
            why = "the iPhone was not reported removed";
        else if (now >= at + QUICK_BACK_MS && now >= began + 20 * QUICK_TICK_MS)
            why = "the iPhone did not come back";
        else
            sleep_ms(QUICK_TICK_MS);
    }
    if (!why) {
        cp_usb_qnx_mark(USB_REC_LISTED);
        LOGI(TAG, "quick recovery: the iPhone is back, seen %d ms after the light reset", (int)(now_ms() - at));
        q = quick_phone(&in, &why);
    }
    if (why) {
        cp_hangrec_open();
        cp_hangrec(CP_LOG_WARN, TAG, "quick recovery given up %d ms after the light reset, %s: on to the port's power",
                   (int)(now_ms() - at), why);
        cp_ehci_log("as the quick recovery is given up");
        cp_ehci_log_queues(1);
        cp_hangrec_close();
        snprintf(by, sizeof(by), "the port's power (quick: %s)", why);
        rec_by(by);
        cp_usb_qnx_mark(USB_REC_FELL_BACK);
        if (conn)
            conn_put();
        pthread_mutex_lock(&g_mx);
        g_early = EARLY_RUNS;
        g_quick = QUICK_NONE;
        pthread_mutex_unlock(&g_mx);
        return early_main(NULL);
    }
    rec_by("the controller's light reset (quick)");
    if (q) {
        int64_t until = now_ms() + QUICK_HOLD_MS;
        cp_usb_qnx_mark(USB_REC_READY);
        LOGI(TAG, "quick recovery: the iPhone is ready %d ms after the light reset%s", (int)(now_ms() - at),
             g_quick_want ? "" : ", held for the next session");
        g_quick = QUICK_HOLDS;
        while (!g_quick_want && now_ms() < until && table_has(&in))
            sleep_ms(QUICK_TICK_MS);
        q_put(q);
        if (!g_quick_want)
            LOGI(TAG, "quick recovery: no longer held");
    }
    conn_put();
    g_quick = QUICK_NONE;
    return NULL;
}

/* ---------------- cp_usb_ncm ---------------- */

struct qncm {
    struct cp_usb_ncm base;
    struct qdev *q;                   /* the phone (gone) */
    struct qdev *cq, *dq;             /* the NCM communication and data interfaces' attachments */
    int comm_if;
    struct cfg_info f;                /* the configuration (data interface, alternate, endpoints) */
    struct xfer *in, *out;            /* opened by n_start */
    struct xfer *notify;              /* the interrupt endpoint, read from n_start on */
    volatile int notify_stop;
    int notifications;
};

/* A CDC notification from the communication interface (CDC 1.2 6.3:
 * bmRequestType 0xA1, bNotificationCode, wValue, wIndex, wLength, data). */
static void log_notification(const uint8_t *b, unsigned len)
{
    unsigned value = len >= 4 ? (unsigned)(b[2] | b[3] << 8) : 0;
    if (len >= 8 && b[1] == 0x00) {
        LOGI(TAG, "NCM notification: NETWORK_CONNECTION %s", value ? "connected" : "disconnected");
    } else if (len >= 16 && b[1] == 0x2a) {
        unsigned long down = (unsigned long)b[8] | (unsigned long)b[9] << 8 |
                             (unsigned long)b[10] << 16 | (unsigned long)b[11] << 24;
        unsigned long up = (unsigned long)b[12] | (unsigned long)b[13] << 8 |
                           (unsigned long)b[14] << 16 | (unsigned long)b[15] << 24;
        LOGI(TAG, "NCM notification: CONNECTION_SPEED_CHANGE down %lu up %lu bit/s", down, up);
    } else {
        char hex[3 * 16 + 1];
        unsigned i;
        hex[0] = 0;
        for (i = 0; i < len && i < 16; i++)
            snprintf(hex + 3 * i, 4, "%02x ", b[i]);
        LOGI(TAG, "NCM notification (%u bytes): %s", len, hex);
    }
}

/* The communication interface's interrupt endpoint: the first read is
 * submitted before alternate 1, and notify_wait (end of n_start, before the
 * first bulk OUT) reads until the link reports connected with a non-zero speed.
 * Without reading these notifications the phone takes no bulk OUT and sends
 * nothing. (Note: keeping NCM bulk IN transfers <= 16384 bytes in cp_net.c
 * avoids crashing io-usb; 32768-byte NCM bulk IN reads kill io-usb regardless
 * of interrupt-endpoint state.) */
#define NOTIFY_WAIT_MS 3000
static void notify_submit(struct qncm *n)
{
    const struct cfg_info *f = &n->f;
    struct xfer *x;
    int rc;
    if (!f->ncm_notify.addr) {
        LOGW(TAG, "NCM: no interrupt endpoint on communication interface %d", f->ncm_comm);
        return;
    }
    if (!(x = xfer_open(n->cq, f->value, f->ncm_comm, 0, f->ncm_notify.addr, f->ncm_notify.mps,
                        "ncm notify")))
        return;
    if (xfer_room(x, x->mps > 64 ? x->mps : 64) != 0) {
        xfer_close(x);
        return;
    }
    x->done = 0;
    usbd_setup_interrupt(x->urb, URB_DIR_IN | URB_SHORT_XFER_OK, x->buf, (_uint32)x->mps);
    rc = usbd_io(x->urb, x->pipe, xfer_cb, x, USBD_TIME_INFINITY);
    if (rc != EOK) {
        LOGW(TAG, "NCM notifications: usbd_io: %s (%d)", strerror(rc), rc);
        xfer_close(x);
        return;
    }
    x->pending = 1;
    n->notify = x;
    LOGI(TAG, "NCM: one notification read on endpoint %02x (packets %u)", f->ncm_notify.addr,
         (unsigned)f->ncm_notify.mps);
}

/* The link, as the notifications read so far describe it. */
struct ncm_link {
    int connected;                    /* the last NETWORK_CONNECTION, or 0x2b with a speed */
    int both;                         /* the last was a 0x2b: its end is still to come */
    unsigned long down, up;           /* the last CONNECTION_SPEED_CHANGE, bit/s; 0 = none */
};

/* Takes in one notification. 1 when data may flow: the link is connected and
 * the speed that belongs to this connection has been read. "Disconnected"
 * also forgets the speed (the next one comes with the next "connected"), and
 * a speed of 0 is the disconnected link's, not a known speed.
 * In the car's logs from 2026.12.26.6 on the iPhone (iOS 27.0.1, which had sent those two before) sends one 0x2b in place of
 * each such pair; it is not in CDC 1.2, what it means is taken from where it comes: 10 bytes of data, 00 01, then
 * ff ff ff ff 00 00 00 00, or all zero in place of "disconnected" and speed 0. Its last 2 bytes come as a packet of their
 * own, which has to be read, too. */
static int ncm_link_take(struct ncm_link *l, const uint8_t *b, unsigned len)
{
    int both = l->both;
    l->both = 0;
    if (len < 8)
        return both && l->connected;
    if (len >= 16 && b[1] == 0x2b) {
        l->both = 1;
        l->connected = (b[10] | b[11] | b[12] | b[13]) != 0;
        l->down = l->up = 0;
        return 0;
    }
    if (len >= 8 && b[1] == 0x00) {
        l->connected = (b[2] | b[3] << 8) != 0;
        if (!l->connected)
            l->down = l->up = 0;
    } else if (len >= 16 && b[1] == 0x2a) {
        l->down = (unsigned long)b[8] | (unsigned long)b[9] << 8 | (unsigned long)b[10] << 16 |
                  (unsigned long)b[11] << 24;
        l->up = (unsigned long)b[12] | (unsigned long)b[13] << 8 | (unsigned long)b[14] << 16 |
                (unsigned long)b[15] << 24;
    }
    return l->connected && l->down && l->up;
}

/* Reads the phone's notifications until the link is connected at a non-zero
 * speed (ncm_link_take), or NOTIFY_WAIT_MS passes (then proceeds anyway); each
 * read is submitted from here (n_start's thread), never from a callback, and
 * none stays submitted afterwards. The phone does not accept bulk OUT until
 * its non-zero CONNECTION_SPEED_CHANGE (100 Mbit/s) has been read; on a
 * reconnect without replugging, it first sends "disconnected" and speed 0 for
 * the old link before "connected" and 100 Mbit/s, so speed 0 must not count as
 * a valid link speed. */
static void notify_wait(struct qncm *n)
{
    struct xfer *x = n->notify;
    struct ncm_link link;
    int64_t start = now_ms(), until = start + NOTIFY_WAIT_MS;
    int got, flow, rc;
    if (!x)
        return;
    memset(&link, 0, sizeof(link));
    for (;;) {
        while (!xfer_wait(x, 100)) {
            if (n->q->gone || now_ms() >= until) {
                LOGW(TAG, "NCM: notifications not complete in %d ms (connection %d, speed %lu/%lu, "
                          "%d read)%s: going on", (int)(now_ms() - start), link.connected, link.down,
                     link.up, n->notifications, n->q->gone ? ", the iPhone is gone" : "");
                if (xfer_cancel(x) == 0) {
                    xfer_close(x);
                    n->notify = NULL;
                }
                return;
            }
        }
        got = xfer_result(x);
        if (got <= 0) {
            LOGW(TAG, "NCM: a notification read ended without data (%d) after %d ms (connection %d, "
                      "speed %lu/%lu, %d read)", got, (int)(now_ms() - start), link.connected,
                 link.down, link.up, n->notifications);
            return;
        }
        n->notifications++;
        log_notification(x->buf, (unsigned)got);
        flow = ncm_link_take(&link, x->buf, (unsigned)got);
        LOGI(TAG, "NCM: notification %d, %d ms into the wait: connection %d, speed %lu/%lu: %s",
             n->notifications, (int)(now_ms() - start), link.connected, link.down, link.up,
             flow ? "complete" : "reading on");
        if (flow) {
            LOGI(TAG, "NCM: link connected and speed known: data may flow (no further notification "
                      "read) after %d notifications, %d ms", n->notifications, (int)(now_ms() - start));
            return;
        }
        if (now_ms() >= until) {      /* a phone that keeps notifying must not hold us here */
            LOGW(TAG, "NCM: notifications not complete in %d ms (connection %d, speed %lu/%lu, "
                      "%d read, more coming): going on", (int)(now_ms() - start), link.connected,
                 link.down, link.up, n->notifications);
            return;
        }
        pthread_mutex_lock(&x->m);
        x->done = 0;
        pthread_mutex_unlock(&x->m);
        usbd_setup_interrupt(x->urb, URB_DIR_IN | URB_SHORT_XFER_OK, x->buf, (_uint32)x->mps);
        rc = usbd_io(x->urb, x->pipe, xfer_cb, x, USBD_TIME_INFINITY);
        if (rc != EOK) {
            LOGW(TAG, "NCM notifications: usbd_io: %s (%d)", strerror(rc), rc);
            return;
        }
        x->pending = 1;
    }
}

/* 0, or -1 if the read did not end after the abort: then n must stay
 * allocated (a late callback would use the transfer). */
static int notify_stop(struct qncm *n)
{
    if (!n->notify)
        return 0;
    n->notify_stop = 1;
    LOGI(TAG, "NCM: %d notifications", n->notifications);
    if (xfer_cancel(n->notify) != 0) {   /* aborts a read still submitted, waits for it */
        LOGW(TAG, "NCM notifications: read did not end: leaving the NCM state allocated");
        return -1;
    }
    xfer_close(n->notify);
    n->notify = NULL;
    return 0;
}

static int n_control(struct cp_usb_ncm *b, uint8_t request_type, uint8_t request, uint16_t value,
                     uint8_t *data, uint16_t len, int timeout_ms)
{
    struct qncm *n = (struct qncm *)b;
    if (n->q->gone)
        return -1;
    return q_control(n->cq, request_type, request, value, (uint16_t)n->comm_if, data, len,
                     timeout_ms > 0 ? timeout_ms : CTL_TIMEOUT_MS);
}

static int n_write(struct cp_usb_ncm *b, const uint8_t *buf, size_t len)
{
    struct qncm *n = (struct qncm *)b;
    if (n->q->gone || !n->out)
        return -1;
    return phone_out(n->q, n->out, buf, len);
}

static int n_read(struct cp_usb_ncm *b, size_t cap, const uint8_t **data, int timeout_ms)
{
    struct qncm *n = (struct qncm *)b;
    int r;
    if (n->q->gone || !n->in)
        return -1;
    r = bulk_in_view(n->in, cap, data, &b->in_mode, timeout_ms);
    return r == 0 && n->q->gone ? -1 : r;
}

/* The data interface's alternate setting with the endpoints, then its pipes.
 * Reads the setting back from the phone (GET_INTERFACE) to show it took. */
static int n_start(struct cp_usb_ncm *b)
{
    struct qncm *n = (struct qncm *)b;
    const struct cfg_info *f = &n->f;
    uint8_t alt = 0xff;
    int rc;
    if (n->q->gone)
        return -1;
    if (n->in || n->out)
        return 0;
    notify_submit(n);   /* before alternate 1: the phone notifies on the switch */
    rc = usbd_select_interface(n->dq->dev, (_uint8)f->ncm_data, (_uint8)f->ncm_alt);
    if (rc != EOK) {
        LOGE(TAG, "cannot select NCM data interface %d alternate %d: %s (%d)", f->ncm_data,
             f->ncm_alt, strerror(rc), rc);
        return -1;
    }
    /* GET_INTERFACE: bmRequestType 0x81 (standard, interface), request 0x0A. */
    if (q_control(n->dq, 0x81, 0x0a, 0, (uint16_t)f->ncm_data, &alt, 1, CTL_TIMEOUT_MS) == 1)
        LOGI(TAG, "NCM data interface %d: the phone reports alternate %u (selected %d)", f->ncm_data,
             (unsigned)alt, f->ncm_alt);
    else
        LOGW(TAG, "NCM data interface %d: GET_INTERFACE failed (selected %d)", f->ncm_data, f->ncm_alt);
    n->in = xfer_open(n->dq, f->value, f->ncm_data, f->ncm_alt, f->ncm_in.addr, f->ncm_in.mps, "ncm in");
    n->out = xfer_open(n->dq, f->value, f->ncm_data, f->ncm_alt, f->ncm_out.addr, f->ncm_out.mps,
                       "ncm out");
    if (!n->in || !n->out) {
        xfer_close(n->in);
        xfer_close(n->out);
        n->in = n->out = NULL;
        return -1;
    }
    n->in->log = &g_in_log[0];
    n->in->log->n = 0;
    n->out->outs = &g_outs[0];
    notify_wait(n);   /* wait until the phone reports the link connected with a speed before bulk OUT */
    return 0;
}

static void n_free(struct cp_usb_ncm *b)
{
    struct qncm *n = (struct qncm *)b;
    if (notify_stop(n) != 0)
        return;
    xfer_close(n->in);
    xfer_close(n->out);
    if (n->dq)
        q_put(n->dq);
    if (n->cq)
        q_put(n->cq);
    q_put(n->q);
    free(n);
}

/* ---------------- open ---------------- */

/* The phone is attached and its active configuration f is the CarPlay one
 * (cp_usb_qnx_open switches it first): attach the interfaces, open the pipes.
 * Takes the reference on q (released on failure). */
static struct cp_usb *finish_open(struct qdev *q, const struct cfg_info *f,
                                  const usbd_device_descriptor_t *dd, struct cp_usb_ncm **ncm)
{
    struct qusb *u = calloc(1, sizeof(*u));
    struct qncm *n = NULL;
    int64_t t0;
    int rc;
    if (!u)
        goto fail;
    u->q = q;
    LOGI(TAG, "%s speed: bulk IN transfers of up to 16384 bytes", f->mux_in.mps < 512 ? "full" : "high");
    g_outs[0] = g_outs[1] = 0;
    g_in_log[0].n = 0;                   /* else the last session's, if NCM does not start */
    pthread_mutex_lock(&g_mx);
    g_hangs = g_moved = 0;
    g_out_since[0] = g_out_since[1] = g_stalled_at = 0;
    g_open = q;
    q->reconfig_until = now_ms() + 60000;   /* until the selections below are done */
    pthread_mutex_unlock(&g_mx);
    get_string(q, dd->iSerialNumber, u->base.serial, sizeof(u->base.serial));
    if (!(u->mq = attach_iface(q, f->value, f->mux_if, "usbmux")))
        goto fail;
    u->in = xfer_open(u->mq, f->value, f->mux_if, 0, f->mux_in.addr, f->mux_in.mps, "usbmux in");
    u->out = xfer_open(u->mq, f->value, f->mux_if, 0, f->mux_out.addr, f->mux_out.mps, "usbmux out");
    if (!u->in || !u->out)
        goto fail;
    u->in->log = &g_in_log[1];
    u->in->log->n = 0;
    u->out->outs = &g_outs[1];
    u->base.write = u_write;
    u->base.read = u_read;
    u->base.free = u_free;

    if (ncm) {
        char mac[32];
        if (!(n = calloc(1, sizeof(*n))))
            goto fail;
        n->q = q;
        n->comm_if = f->ncm_comm;
        if (!(n->cq = attach_iface(q, f->value, f->ncm_comm, "NCM communication")) ||
            !(n->dq = attach_iface(q, f->value, f->ncm_data, "NCM data")))
            goto fail;
        n->f = *f;
        /* Alternate setting 0 resets the NCM function; n_start selects the
         * one with the endpoints after the setup requests (cdc_ncm's order). */
        t0 = now_ms();
        rc = usbd_select_interface(n->dq->dev, (_uint8)f->ncm_data, 0);
        if (rc != EOK)
            LOGW(TAG, "NCM data interface %d alternate 0: %s (%d)", f->ncm_data, strerror(rc), rc);
        if (rc != EOK && now_ms() - t0 >= DEAD_CTL_MS) {
            /* Every subsequent transfer would hang as well. */
            pthread_mutex_lock(&g_mx);
            g_dead = 1;
            g_dead_inst = q->inst;
            pthread_mutex_unlock(&g_mx);
            LOGE(TAG, "the iPhone does not answer on USB");
            g_open_hung = 1;             /* io-usb may report the removal right now, which clears g_dead */
            goto fail;
        }
        get_string(q, f->mac_index, mac, sizeof(mac));
        if (strlen(mac) < 12 || parse_mac(mac, n->base.phone_mac) != 0)
            LOGW(TAG, "NCM: no usable iMACAddress (index %d, %u characters)", f->mac_index, cp_log_len(mac));
        n->base.max_segment = f->max_segment ? f->max_segment : 1514;
        n->base.control = n_control;
        n->base.start = n_start;
        n->base.write = n_write;
        n->base.read = n_read;
        n->base.free = n_free;
        pthread_mutex_lock(&g_mx);
        q->refs++;
        pthread_mutex_unlock(&g_mx);
        LOGI(TAG, "NCM: communication interface %d, data interface %d alt %d, endpoints %02x/%02x "
                  "(packets %u/%u), max segment %u",
             f->ncm_comm, f->ncm_data, f->ncm_alt, f->ncm_out.addr, f->ncm_in.addr,
             (unsigned)f->ncm_out.mps, (unsigned)f->ncm_in.mps,
             (unsigned)n->base.max_segment);
        *ncm = &n->base;
    }
    pthread_mutex_lock(&g_mx);
    q->reconfig_until = now_ms() + RECONFIG_GRACE_MS;
    pthread_mutex_unlock(&g_mx);
    LOGI(TAG, "iPhone %04x:%04x in CarPlay mode (configuration %d, usbmux interface %d, "
              "endpoints %02x/%02x, packets %u/%u)", (unsigned)dd->idVendor, (unsigned)dd->idProduct,
         f->value, f->mux_if, f->mux_out.addr, f->mux_in.addr,
         (unsigned)f->mux_out.mps, (unsigned)f->mux_in.mps);
    return &u->base;

fail:
    if (n) {
        xfer_close(n->in);
        xfer_close(n->out);
        if (n->dq)
            q_put(n->dq);
        if (n->cq)
            q_put(n->cq);
        free(n);
    }
    if (ncm)
        *ncm = NULL;
    if (u) {
        xfer_close(u->in);
        xfer_close(u->out);
        if (u->mq)
            q_put(u->mq);
        free(u);
    }
    q_put(q);
    return NULL;
}

/* Until io-usb's list is no longer the one with this count of changes (g_changes), 250 ms at most. Then a moment more: it
 * reports a phone's interfaces one by one, within a few ms. */
static void wait_change(unsigned changes)
{
    int t;
    for (t = 0; t < 250; t += QUICK_TICK_MS) {
        if ((int)(g_changes - changes) > 0) {
            sleep_ms(2 * QUICK_TICK_MS);
            return;
        }
        sleep_ms(QUICK_TICK_MS);
    }
}

/* An open long after a hang: nobody waited for it, so its time says nothing. */
static void rec_late(void)
{
    pthread_mutex_lock(&g_rec_lock);
    if (g_rec.at[USB_REC_DATA] && now_ms() - g_rec.at[USB_REC_DATA] > REC_LATE_MS)
        memset(&g_rec, 0, sizeof(g_rec));
    pthread_mutex_unlock(&g_rec_lock);
}

struct cp_usb *cp_usb_qnx_open(int64_t deadline_ms, int (*cancelled)(void), struct cp_usb_ncm **ncm)
{
    usbd_device_instance_t in, skip, scanned;
    int requested = 0, skipping = 0, announced = 0, told_no_ncm = 0, last_err = 0, have_scanned = 0;
    int gone = 0;                                /* the last scan's descriptor reads said ENODEV */
    int step = TRIED_NONE, listed, timed_out;    /* step: recover_usb's */
    unsigned changes;                            /* g_changes before the look */
    int64_t skip_since = 0, scanned_at = 0, busy_since = 0;    /* busy_since: the first EBUSY of a run of them */
    if (ncm)
        *ncm = NULL;
    g_lost = 0;
    g_hung_gone = 0;
    rec_late();
    cp_usb_qnx_mark(USB_REC_NEXT);
    g_quick_want = 1;
    /* A second at most: the port gets its power back in any case. The quick recovery before that: some 7 s at most, most
     * often it is done and only lets go of the phone. */
    while (g_early == EARLY_RUNS || g_quick == QUICK_RUNS || g_quick == QUICK_HOLDS) {
        if (g_early != EARLY_RUNS && cancelled && cancelled())
            return NULL;
        sleep_ms(QUICK_TICK_MS);
    }
    g_quick = QUICK_NONE;
    g_quick_use = access(CPL_QUICKREC_OFF, F_OK) != 0;
    LOGI(TAG, "quick recovery after a USB hang: %s", g_quick_use ? "on" : "off (quickrec.off)");
    g_hung_gone = 0;
    pthread_mutex_lock(&g_mx);
    g_unstick_at = 0;
    pthread_mutex_unlock(&g_mx);
    /* Right after boot io-usb may not be up yet (ENOENT): keep trying until
     * the deadline. */
    while (conn_get() != 0) {
        timed_out = now_ms() >= deadline_ms;
        if (timed_out && g_unrecovered)
            g_lost = 1;
        if (timed_out || (cancelled && cancelled()))
            return NULL;
        if (g_down && step < TRIED_IO_USB) {    /* we ended it, and nobody else starts it */
            if (recover_usb(&step, cancelled) != 0)
                return NULL;
            if (deadline_ms < now_ms() + AFTER_RESTART_MS)
                deadline_ms = now_ms() + AFTER_RESTART_MS;
            continue;
        }
        sleep_ms(1000);
    }
    memset(&skip, 0, sizeof(skip));
    memset(&scanned, 0, sizeof(scanned));
    /* The last session ended that way and the phone did not come back. */
    if (step < TRIED_IO_USB && (g_down || (g_dead && still_dead()) || still_unrecovered(cancelled))) {
        if (recover_usb(&step, cancelled) != 0) {
            conn_put();
            return NULL;
        }
        if (deadline_ms < now_ms() + AFTER_RESTART_MS)
            deadline_ms = now_ms() + AFTER_RESTART_MS;
    }
    for (;;) {
        /* Before every look, so that no path that goes round again (a configuration switch above all) can skip it. */
        timed_out = now_ms() >= deadline_ms;
        if (timed_out || (cancelled && cancelled())) {
            LOGE(TAG, gone && table_has(&skip)
                          ? "io-usb lists the iPhone, but it does not answer (No such device): unplug it and plug "
                            "it in again, or try another cable"
                      : busy_since ? "another driver still holds the iPhone"
                      : requested ? "the iPhone did not come back with a CarPlay configuration"
                                  : "no iPhone on USB");
            cp_ehci_log_ports(timed_out ? "timeout" : "cancel");    /* over-current, or port 0 without power? */
            if (timed_out && g_unrecovered && !nothing_plugged_in()) {
                g_lost = 2;
                LOGE(TAG, "the iPhone did not come back after the USB hang: replug it, or restart the CIC");
            }
            break;
        }
        if (skipping && (!table_has(&skip) || now_ms() - skip_since > 5000))
            skipping = 0;    /* the skipped phone is gone (or 5 s passed): look at all */
        /* It left and is listed again, after the CarPlay mode request above all: with the same path, devno and
         * generation, but looked at at once. The 3 s below are for a phone that stays as it was. */
        if (have_scanned && !table_has(&scanned))
            have_scanned = 0;
        changes = g_changes;
        listed = pick_phone(&in, skipping ? &skip : NULL);
        if (!listed)
            busy_since = 0;    /* unplugged while held: a later EBUSY starts a new run */
        if (listed && (!have_scanned || !same_dev(&in, &scanned) || now_ms() - scanned_at > 3000)) {
            int err = 0;
            struct qdev *q = q_attach(&in, &err);
            if (!q) {
                if (err != last_err)
                    LOGW(TAG, "usbd_attach iPhone path=%u devno=%u: %s (%d)%s", (unsigned)in.path,
                         (unsigned)in.devno, strerror(err), err,
                         err == EBUSY ? ": another driver holds it" : "");
                last_err = err;
                if (err != EBUSY) {
                    busy_since = 0;
                } else if (!busy_since) {
                    busy_since = now_ms();
                } else if (now_ms() - busy_since >= BUSY_FOR_MS) {
                    LOGE(TAG, "another driver held the iPhone for %d s", BUSY_FOR_MS / 1000);
                    break;
                }
            } else {
                struct usbd_desc_node *node;
                usbd_device_descriptor_t *ddp = usbd_device_descriptor(q->dev, &node), ddc;
                const usbd_device_descriptor_t *dd = NULL;
                struct cfg_info best;
                memset(&best, 0, sizeof(best));
                last_err = 0;
                if (busy_since)
                    LOGI(TAG, "attached the iPhone after another driver held it for %lld ms",
                         (long long)(now_ms() - busy_since));
                busy_since = 0;
                if (ddp) {
                    ddc = *ddp;    /* a copy: the tree may change with the configuration */
                    dd = &ddc;
                    LOGI(TAG, "iPhone %04x:%04x, %u configurations, active %u",
                         (unsigned)dd->idVendor, (unsigned)dd->idProduct,
                         (unsigned)dd->bNumConfigurations, (unsigned)in.config);
                    gone = scan_configs(q, dd->bNumConfigurations, &best) == ENODEV;
                    if (gone) {
                        /* Switching it would report success, and the next connection would list it in the same
                         * configuration again, over and over. Looked at again once io-usb no longer lists it,
                         * or after 5 s. */
                        LOGW(TAG, "iPhone path=%u devno=%u: its descriptors cannot be read (No such device), "
                                  "though io-usb lists it", (unsigned)in.path, (unsigned)in.devno);
                        q_put(q);
                        skip = in;
                        skipping = 1;
                        skip_since = now_ms();
                        have_scanned = 0;
                        sleep_ms(250);
                        continue;
                    }
                }
                cp_usb_qnx_mark(USB_REC_LISTED);
                scanned = in;
                have_scanned = 1;
                scanned_at = now_ms();
                if (dd && best.value > 0 && (best.mux_out.mps < 512 || best.mux_in.mps < 512) &&
                    step < TRIED_IO_USB) {
                    LOGW(TAG, "iPhone path=%u is at full speed (usbmux packets %u/%u, OHCI instead of EHCI): "
                              "restarting io-usb",
                         (unsigned)in.path, (unsigned)best.mux_out.mps, (unsigned)best.mux_in.mps);
                    q_put(q);
                    if (cancelled && cancelled())
                        break;
                    step = TRIED_IO_USB;
                    if ((err = restart_io_usb()) == 1)
                        LOGW(TAG, "going on at full speed: replug the iPhone to get it back to high speed");
                    else if (err != 0)
                        break;
                    if (deadline_ms < now_ms() + AFTER_RESTART_MS)
                        deadline_ms = now_ms() + AFTER_RESTART_MS;
                    requested = skipping = have_scanned = announced = 0;
                    continue;
                }
                if (dd && best.value > 0 && in.config != (_uint32)best.value) {
                    /* Switch, then reconnect: io-usb reports the new
                     * configuration's interfaces only to a new connection. */
                    int rc;
                    pthread_mutex_lock(&g_mx);
                    g_open = q;
                    q->reconfig_until = now_ms() + RECONFIG_GRACE_MS;
                    pthread_mutex_unlock(&g_mx);
                    rc = usbd_select_config(q->dev, (_uint8)best.value);
                    if (rc != EOK)
                        LOGE(TAG, "cannot switch the iPhone from configuration %u to %d: %s (%d)",
                             (unsigned)in.config, best.value, strerror(rc), rc);
                    else
                        LOGI(TAG, "iPhone switched from configuration %u to %d", (unsigned)in.config,
                             best.value);
                    q_put(q);
                    if (rc != EOK)
                        break;
                    changes = g_changes;
                    if (conn_renew() != 0)
                        break;
                    have_scanned = 0;
                    skipping = 0;    /* same path/devno/generation as before the switch */
                    wait_change(changes);    /* the renewed list: its interfaces within a ms or two */
                    continue;
                }
                if (dd && best.value > 0) {
                    struct cp_usb *u;
                    g_open_hung = g_hung_gone = 0;
                    u = finish_open(q, &best, dd, ncm);
                    if (u || !g_open_hung || step == TRIED_IO_USB) {
                        if (u) {
                            cp_usb_qnx_mark(USB_REC_OPENED);
                            g_unrecovered = 0;
                            cp_ehci_log("at the start");    /* what a good one looks like */
                            cp_ehci_log_chip("at the start");
                            cp_ehci_pci_stock();            /* no bulk transfer is out yet */
                            cp_ohci_rest(1);
                            (void)cp_iousb_restartable();   /* logs whether a hang could end in a restart */
                        }
                        conn_put();
                        return u;
                    }
                    /* Dead. If io-usb drops the phone now, it was unplugged meanwhile: look again. */
                    sleep_ms(500);
                    if (still_dead()) {
                        if (recover_usb(&step, cancelled) != 0)
                            break;
                    }
                    if (deadline_ms < now_ms() + AFTER_RESTART_MS)
                        deadline_ms = now_ms() + AFTER_RESTART_MS;
                    requested = skipping = have_scanned = announced = 0;
                    continue;
                }
                if (dd && !requested) {
                    uint8_t mode[4] = {0, 0, 0, 0}, answer = 0;
                    int rc;
                    if (q_control(q, 0xc0, CP_USB_GET_MODE, 0, 0, mode, 4, 1000) == 4)
                        LOGI(TAG, "iPhone mode %u:%u:%u:%u", mode[0], mode[1], mode[2], mode[3]);
                    rc = q_control(q, 0xc0, CP_USB_SET_MODE, 0, CP_USB_MODE_CARPLAY, &answer, 1, 1000);
                    if (rc == 1)
                        LOGI(TAG, "asked the iPhone to re-enumerate for CarPlay (answer 0x%02x)", answer);
                    else
                        LOGW(TAG, "CarPlay mode request failed (the phone may still re-enumerate)");
                    requested = 1;
                    skip = in;
                    skipping = 1;
                    skip_since = now_ms();
                } else if (!told_no_ncm++) {
                    LOGW(TAG, "the iPhone has no configuration with usbmux and CDC NCM%s",
                         requested ? " after the CarPlay mode request" : "");
                }
                q_put(q);
            }
        } else if (!announced++) {
            LOGI(TAG, "waiting for an iPhone on USB");
            cp_ehci_log_ports("wait");       /* none listed, or a listed one that was scanned just before */
        }
        wait_change(changes);
    }
    conn_put();
    return NULL;
}

/* ---------------- watch ---------------- */

int cp_usb_qnx_watch_start(void (*arrived)(void *user), void *user)
{
    int rc = 0;
    pthread_mutex_lock(&g_watch_lock);
    pthread_mutex_lock(&g_cb_lock);
    g_arrived = arrived;
    g_arrived_user = user;
    pthread_mutex_unlock(&g_cb_lock);
    if (!g_watching) {
        if (conn_get() == 0) {
            g_watching = 1;
        } else {
            pthread_mutex_lock(&g_cb_lock);
            g_arrived = NULL;
            g_arrived_user = NULL;
            pthread_mutex_unlock(&g_cb_lock);
            rc = -1;
        }
    }
    pthread_mutex_unlock(&g_watch_lock);
    return rc;
}

void cp_usb_qnx_watch_stop(void)
{
    pthread_mutex_lock(&g_watch_lock);
    /* Taking g_cb_lock waits for a callback in progress; none comes after. */
    pthread_mutex_lock(&g_cb_lock);
    g_arrived = NULL;
    g_arrived_user = NULL;
    pthread_mutex_unlock(&g_cb_lock);
    if (g_watching) {
        g_watching = 0;
        conn_put();
    }
    pthread_mutex_unlock(&g_watch_lock);
}

int cp_usb_qnx_dead(void)
{
    int away;
    pthread_mutex_lock(&g_mx);
    away = g_dead || early_away();
    pthread_mutex_unlock(&g_mx);
    return away;
}

int cp_usb_qnx_hung(void)
{
    int quick;
    pthread_mutex_lock(&g_mx);
    quick = quick_on();
    pthread_mutex_unlock(&g_mx);
    return quick ? 3 : cp_usb_qnx_dead() ? 1 : g_hung_gone ? 2 : 0;
}

void cp_usb_qnx_hung_over(void)
{
    pthread_mutex_lock(&g_mx);
    g_hung_gone = 0;
    if (g_early == EARLY_ON)
        g_early = EARLY_NONE;
    pthread_mutex_unlock(&g_mx);
}

int cp_usb_qnx_plugged(void)
{
    return !nothing_plugged_in();
}

int cp_usb_qnx_lost(void)
{
    return g_lost;
}

void cp_usb_qnx_on_restart(void (*hook)(int up))
{
    g_restart_hook = hook;
}

void cp_usb_qnx_counts(struct cp_usb_qnx_counts *c)
{
    c->in = g_in_log[0].n + g_in_log[1].n;
    c->out = g_outs[0] + g_outs[1];
    c->in_bytes = g_in_bytes[0] + g_in_bytes[1];
    c->out_bytes = g_out_bytes[0] + g_out_bytes[1];
    pthread_mutex_lock(&g_mx);
    c->hangs = g_hangs;
    c->moved = g_moved;
    pthread_mutex_unlock(&g_mx);
    c->mux_read = 16384;
}

int cp_usb_qnx_apple_present(void)
{
    int i, n = 0;
    pthread_mutex_lock(&g_mx);
    for (i = 0; i < g_ninst; i++)
        if (IS_IPHONE(g_inst[i].ident.vendor, g_inst[i].ident.device))
            n++;
    if (early_away())                    /* still plugged in, as far as we know */
        n++;
    pthread_mutex_unlock(&g_mx);
    return n > 0;
}

#else /* !__QNX__ */

struct cp_usb *cp_usb_qnx_open(int64_t deadline_ms, int (*cancelled)(void), struct cp_usb_ncm **ncm)
{
    (void)deadline_ms; (void)cancelled;
    if (ncm)
        *ncm = NULL;
    LOGE(TAG, "built without QNX libusbdi: no wired CarPlay on this platform");
    return NULL;
}

int cp_usb_qnx_watch_start(void (*arrived)(void *user), void *user)
{
    (void)arrived; (void)user;
    LOGE(TAG, "built without QNX libusbdi: no USB watch on this platform");
    return -1;
}

void cp_usb_qnx_watch_stop(void)
{
}

int cp_usb_qnx_apple_present(void)
{
    return 0;
}

int cp_usb_qnx_dead(void)
{
    return 0;
}

int cp_usb_qnx_hung(void)
{
    return 0;
}

void cp_usb_qnx_hung_over(void)
{
}

int cp_usb_qnx_plugged(void)
{
    return 0;
}

int cp_usb_qnx_lost(void)
{
    return 0;
}

void cp_usb_qnx_closed(void)
{
}

void cp_usb_qnx_mark(enum usb_rec_step step)
{
    (void)step;
}

void cp_usb_qnx_on_restart(void (*hook)(int up))
{
    (void)hook;
}

void cp_usb_qnx_counts(struct cp_usb_qnx_counts *c)
{
    memset(c, 0, sizeof(*c));
}

#endif
