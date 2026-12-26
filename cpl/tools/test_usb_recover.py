"""The recovery after a USB hang (src/cic/usb_qnx.c) with a made-up io-usb and clock: the port goes off once the session has let
go of the iPhone and not before, the next open only waits for the rest, and the watch does not take the iPhone's return for a
plug-in. Then the recovery's log line (usb_rectime.h) and what an iPhone says about its network link (ncm_link_take)."""
from pathlib import Path
import re
import subprocess
import tempfile

cic = Path(__file__).resolve().parents[1] / "src/cic"
src = (cic / "usb_qnx.c").read_text()


def take(start):
    m = re.search(start + r"[^;{]*\n?\{\n.*?\n\}\n", src, re.S | re.M)
    assert m, start
    return m.group(0)


defs = "\n".join(re.search(rf"^#define {n}\b.*$", src, re.M).group(0) for n in (
    "PORT_OFF_MS", "PORT_BACK_MS", "PORT_OFF_LONG_MS", "PORT_BACK_LONG_MS", "MAX_INST", "REC_LATE_MS", "STALL_MS", "STALL_ERR_MS",
    "UNSTICK_REMOVED_MS"))
head = r"""
#undef NDEBUG
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "usb_rectime.h"
#define LOGW(t, ...) do { snprintf(g_msg, sizeof(g_msg), __VA_ARGS__); if (strstr(g_msg, "USB recovery")) strcpy(g_line, g_msg); } while (0)
#define LOGE LOGW
#define LOGI LOGW
#define LOGD LOGW
#define cp_hangrec(l, t, ...) LOGW(t, __VA_ARGS__)
#define cp_hangrec_open() (void)0
#define cp_hangrec_close() (void)0
#define IS_PHONE(v, p) ((v) == 0x05ac)
#define IS_IPHONE IS_PHONE
typedef uint8_t _uint8;
typedef uint32_t _uint32;
struct ident { unsigned vendor, device, dclass, subclass, protocol; };
typedef struct { unsigned path, devno, generation, config, iface, alternate; struct ident ident; } usbd_device_instance_t;
struct usbd_connection;
struct qdev { usbd_device_instance_t inst; int gone; int64_t reconfig_until; };
static char g_msg[400], g_line[400];
static pthread_mutex_t g_mx = PTHREAD_MUTEX_INITIALIZER, g_cb_lock = PTHREAD_MUTEX_INITIALIZER, g_rec_lock = PTHREAD_MUTEX_INITIALIZER;
static usbd_device_instance_t g_inst[32], g_dead_inst;
static int g_ninst, g_unrecovered, g_dead, g_hung_gone, g_unstick_on, g_down, g_lost;
static unsigned g_removals, g_inserts, g_hangs, g_early_removals, g_early_inserts;
static int64_t g_unstick_at, g_out_since[2], g_stalled_at, g_early_on, g_now;
static uint32_t g_last_in;
static struct qdev *g_open;
enum { EARLY_NONE, EARLY_RUNS, EARLY_ON };
static int g_early;
static struct usb_rec g_rec;
static void (*g_arrived)(void *);
static void *g_arrived_user;
static int64_t now_ms(void) { return g_now; }

/* The phone on its port: what io-usb lists, when that changes, whether this process is connected to it. */
static int connected, listed, plugged, n_cycle, n_restart, n_arrived, late_ms, sick;
static unsigned listed_cfg;
static int64_t gone_at, back_at;
static void on_insert(struct usbd_connection *c, usbd_device_instance_t *in);
static void on_remove(struct usbd_connection *c, usbd_device_instance_t *in);
static usbd_device_instance_t phone(unsigned cfg)
{ usbd_device_instance_t d = {2, 1, 0, cfg, 0, 0, {0x05ac, 0x12a8, 6, 1, 1}}; return d; }
static void sleep_ms(int ms)
{
    int64_t end = g_now + ms;
    for (; g_now < end; g_now++) {
        usbd_device_instance_t d = phone(listed_cfg);
        if (gone_at && g_now >= gone_at) { gone_at = 0; if (listed && connected) on_remove(NULL, &d); listed = 0; }
        if (back_at && g_now >= back_at && !gone_at) {
            back_at = 0; listed = 1; listed_cfg = 1; d = phone(1);
            if (connected) on_insert(NULL, &d);
        }
    }
}
static void connect_io_usb(void)
{ usbd_device_instance_t d = phone(listed_cfg); connected = 1; g_ninst = 0; if (listed) on_insert(NULL, &d); }
static int cp_ehci_port_cycle(int off)
{
    assert(!g_open);                                /* nothing of ours may be attached */
    n_cycle++;
    if (!plugged) return -1;
    gone_at = g_now + 1070 + late_ms;
    back_at = sick && off < 3000 ? 0 : g_now + off + 100 + 4560;       /* 4.56 s from the power on: all recoveries in the logs */
    sleep_ms(off + 100);
    return 0;
}
static int cp_ehci_port_owned(void) { return 0; }
static int nothing_plugged_in(void) { return !plugged; }
static int restart_io_usb(void) { n_restart++; return -1; }
static int make_thread(pthread_t *t, void *a, void *(*fn)(void *), void *u) { (void)t; (void)a; fn(u); return 0; }
#define pthread_create make_thread
static void arrived(void *u) { (void)u; n_arrived++; }
"""
tail = r"""
/* The hang at 10 s, seen 500 ms after the last data, given up 100 ms later. watch: auto-open's connection stays. */
static struct qdev q;
static void hang(int watch)
{
    memset(&g_rec, 0, sizeof g_rec);
    g_line[0] = 0;
    g_now = 10000; connected = watch; listed = plugged = 1; listed_cfg = 6; gone_at = back_at = 0;
    n_cycle = n_restart = n_arrived = late_ms = sick = 0;
    g_inst[0] = phone(6); g_ninst = watch; g_early = EARLY_NONE; g_unrecovered = g_hung_gone = g_lost = 0;
    g_arrived = watch ? arrived : NULL;
    memset(&q, 0, sizeof q); q.inst = phone(6); q.gone = 1; g_open = &q;
    g_last_in = 10000; g_unstick_at = 10500; g_now = 10600;
    g_dead = 1; g_dead_inst = q.inst;
    rec_start(g_unstick_at);
}
/* As cp_usb_qnx_open() begins. */
static int reopen(int *step)
{
    g_hung_gone = 0;
    if (!connected) connect_io_usb();
    if ((g_dead && still_dead()) || still_unrecovered(NULL))
        return recover_usb(step, NULL);
    return 0;
}
static int has_new(void) { return g_ninst == 1 && g_inst[0].config == 1; }

int main(void)
{
    int w, step;
    for (w = 0; w < 2; w++) {                       /* auto-open's watch off and on */
        /* as in the car: closed 400 ms later, the next open 3.5 s after the session's end */
        hang(w);
        sleep_ms(400);
        cp_usb_qnx_closed();
        assert(!n_cycle && g_early == EARLY_NONE);  /* still attached: nothing is switched */
        g_open = NULL;
        cp_usb_qnx_closed();
        assert(n_cycle == 1 && g_early == EARLY_ON && cp_usb_qnx_hung() == 1 && cp_usb_qnx_dead());
        assert(cp_usb_qnx_apple_present());         /* not taken as unplugged */
        sleep_ms(3000);
        assert(cp_usb_qnx_hung() == 1 && cp_usb_qnx_apple_present());
        step = TRIED_NONE;
        assert(reopen(&step) == 0 && n_cycle == 1 && !n_restart && has_new() && !g_dead && !g_unrecovered);
        assert(g_now >= 16660 && g_now <= 16660 + 100);     /* 11000 + 1100 + 4560: no time of our own on top */
        assert(!n_arrived);
        assert(!cp_usb_qnx_dead());

        /* the session took longer to end than the phone to come back: still a hang for the plugin, and no wait */
        hang(w); g_open = NULL;
        cp_usb_qnx_closed(); sleep_ms(9000);
        assert(cp_usb_qnx_hung() != 0 && !n_arrived);
        step = TRIED_NONE;
        { int64_t t = g_now; assert(reopen(&step) == 0 && n_cycle == 1 && has_new() && g_now - t <= 50); }

        /* removal reported 3 s late: the phone listed as it hung is not taken for the new one */
        hang(w); g_open = NULL; late_ms = 3000;
        cp_usb_qnx_closed(); sleep_ms(200);
        step = TRIED_NONE;
        assert(reopen(&step) == 0 && n_cycle == 1 && has_new());

        /* it does not come back: the longer switching comes next, as before */
        hang(w); g_open = NULL; sick = 1;
        cp_usb_qnx_closed(); sleep_ms(3000);
        step = TRIED_NONE;
        assert(reopen(&step) == 0 && n_cycle == 2 && step == TRIED_PORT_LONG && has_new());

        /* pulled out by hand: after 7 s it no longer counts as there, and plugged in again it is a plug-in */
        hang(w); g_open = NULL;
        cp_usb_qnx_closed(); back_at = 0; plugged = 0; sleep_ms(PORT_BACK_MS + 100);
        assert(!cp_usb_qnx_apple_present());
        if (w) { assert(!cp_usb_qnx_dead()); back_at = g_now + 1; sleep_ms(5); assert(n_arrived == 1); }

        /* no hang: nothing is switched */
        hang(w); g_open = NULL; g_dead = 0;
        cp_usb_qnx_closed();
        assert(!n_cycle && !cp_usb_qnx_hung());
    }

    /* the log line, with the times of a car's recovery */
    hang(0);
    g_now = 11000; cp_usb_qnx_mark(USB_REC_PORT_OFF);
    g_now = 11050; cp_usb_qnx_mark(USB_REC_PICTURE);        /* the hung session's own: not the end */
    g_now = 16700; cp_usb_qnx_mark(USB_REC_LISTED);
    g_now = 18700; cp_usb_qnx_mark(USB_REC_LISTED);         /* looked at again: the first time counts */
    cp_usb_qnx_mark(USB_REC_OPENED);
    g_now = 19700; cp_usb_qnx_mark(USB_REC_CARKIT);
    assert(!g_line[0]);
    g_now = 22400; cp_usb_qnx_mark(USB_REC_PICTURE);
    assert(!strcmp(g_line, "USB recovery: 12.40 s from the last data to the picture: noticed +0.50, port off +0.50, phone "
                           "listed +5.70, opened +2.00, carkit open +1.00, first picture +2.70"));
    g_line[0] = 0; cp_usb_qnx_mark(USB_REC_PICTURE); assert(!g_line[0]);    /* once */
    hang(0); rec_start(0);                                  /* hung again before the picture */
    assert(strstr(g_line, "NO PICTURE") && strstr(g_line, "port off -, phone listed -"));
    hang(0); g_now += REC_LATE_MS; rec_late(); assert(!g_rec.at[USB_REC_DATA]);

    /* the notifications of the car's logs */
    {
        static const uint8_t conn[8] = {0xa1, 0, 1}, disc[8] = {0xa1, 0, 0}, none[16] = {0xa1, 0x2a, 0, 0, 3, 0, 8};
        static const uint8_t fast[16] = {0xa1, 0x2a, 0, 0, 3, 0, 8, 0, 0, 0xe1, 0xf5, 5, 0, 0xe1, 0xf5, 5};
        static const uint8_t up27[16] = {0xa1, 0x2b, 0, 0, 4, 0, 10, 0, 0, 1, 0xff, 0xff, 0xff, 0xff, 0, 0}, end27[2] = {0, 0};
        static const uint8_t down27[16] = {0xa1, 0x2b, 0, 0, 4, 0, 10, 0, 0, 1};
        struct ncm_link l;
        memset(&l, 0, sizeof l);
        assert(!ncm_link_take(&l, conn, 8) && ncm_link_take(&l, fast, 16));
        memset(&l, 0, sizeof l);
        assert(!ncm_link_take(&l, disc, 8) && !ncm_link_take(&l, none, 16) && !ncm_link_take(&l, conn, 8) && ncm_link_take(&l, fast, 16));
        memset(&l, 0, sizeof l);
        assert(!ncm_link_take(&l, end27, 2) && !ncm_link_take(&l, up27, 16) && ncm_link_take(&l, end27, 2));
        memset(&l, 0, sizeof l);
        assert(!ncm_link_take(&l, down27, 16) && !ncm_link_take(&l, end27, 2) && !ncm_link_take(&l, up27, 16) && ncm_link_take(&l, end27, 2));
    }
    puts("ok");
    return 0;
}
"""
funcs = [r"^static int same_dev\(", r"^static int early_away\(", r"^static void rec_start\(", r"^void cp_usb_qnx_mark\(",
         r"^static void rec_late\(", r"^static void on_insert\(", r"^static int stalled_ms\(", r"^static void on_remove\(",
         r"^static int still_dead\(", r"^static int still_unrecovered\(", r"^static int phone_back\(", r"^static int switch_port\(",
         r"^static int port_back\(", r"^static int cycle_port\(", r"^static void \*early_main\(", r"^void cp_usb_qnx_closed\("]
code = head + defs + "\n" + "\n".join(map(take, funcs))
code += re.search(r"^enum \{ TRIED_NONE.*$", src, re.M).group(0) + "\n" + take(r"^static int recover_usb\(")
code += "\n".join(map(take, [r"^int cp_usb_qnx_dead\(", r"^int cp_usb_qnx_hung\(", r"^int cp_usb_qnx_apple_present\("]))
code += re.search(r"^struct ncm_link \{\n.*?^\};\n", src, re.S | re.M).group(0) + take(r"^static int ncm_link_take\(") + tail
with tempfile.TemporaryDirectory() as tmp:
    c, exe = Path(tmp) / "t.c", Path(tmp) / "t"
    c.write_text(code)
    subprocess.run(["cc", "-std=gnu99", "-Wall", "-Wno-unused", "-Werror", "-fsanitize=address,undefined", f"-I{cic}", c, "-o", exe], check=True)
    subprocess.run([exe], check=True, timeout=60)

# The port only after both halves of the phone are let go, the OHCIs back at work before that.
close = re.search(r"^void usb_iphone_close\(.*?^\}\n", (cic / "usb_iphone_qnx.c").read_text(), re.S | re.M).group(0)
order = [close.index(s) for s in ("cp_net_stop(", "l->ncm->free(", "l->usb->free(", "cp_usb_qnx_closed(")]
assert order == sorted(order)
free = take(r"^static void u_free\(")
assert free.index("cp_ohci_rest(0)") < free.index("q_put(")
