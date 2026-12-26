"""Run cp_usb_qnx_open and scan_configs of src/cic/usb_qnx.c with a made-up io-usb and clock: every way round the loop has to
see the deadline and Disconnect, a phone that is listed but gone (ENODEV) is not switched, and one that comes back after the CarPlay
mode request is looked at at once. argv[1]: another usb_qnx.c."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1] / "src/cic/usb_qnx.c"
src = path.read_text()


def take(start):
    m = re.search(start + r"[^;{]*\n\{\n.*?\n\}\n", src, re.S | re.M)
    assert m, start
    return m.group(0)


head = r"""
#undef NDEBUG
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static unsigned g_changes;
static int g_quick_use;
#define QUICK_TICK_MS 25
#define CPL_QUICKREC_OFF "/nonexistent/quickrec.off"
#define LOGE(t, ...) (void)snprintf(g_msg, sizeof(g_msg), __VA_ARGS__)
#define LOGW(t, ...) do { char b_[400]; (void)snprintf(b_, sizeof(b_), __VA_ARGS__); } while (0)
#define LOGI LOGW
#define LOGD LOGW
#define EOK 0
#define CFG_BUF 4096
#define AFTER_RESTART_MS 25000
#define BUSY_FOR_MS 10000
#define RECONFIG_GRACE_MS 2000
#define USB_DESC_CONFIGURATION 2
#define USB_TYPE_STANDARD 0
#define USB_RECIPIENT_DEVICE 0
#define CP_USB_GET_MODE 0
#define CP_USB_SET_MODE 1
#define CP_USB_MODE_CARPLAY 3
enum { TRIED_NONE, TRIED_PORT, TRIED_PORT_LONG, TRIED_IO_USB };
typedef uint8_t _uint8;
typedef uint32_t _uint32;
typedef struct { int path, devno, config; } usbd_device_instance_t;
typedef struct { int idVendor, idProduct, bNumConfigurations; } usbd_device_descriptor_t;
struct usbd_desc_node;
struct ep { unsigned mps; };
struct cfg_info { int value, interfaces, ncm_comm, ncm_data, ncm_alt; unsigned max_segment; struct ep mux_out, mux_in; };
struct cp_usb { int x; };
struct cp_usb_ncm { int x; };
struct qdev { void *dev; int64_t reconfig_until; };
#define pthread_mutex_lock(m) (void)0
#define pthread_mutex_unlock(m) (void)0
static char g_msg[400];
static int g_lost, g_hung_gone, g_unrecovered, g_down, g_dead, g_open_hung;
static int64_t g_unstick_at, g_now;
static struct qdev g_q, *g_open;
static struct cp_usb g_usb;
/* the phone: listed or not, its configuration; what its descriptor reads say; whether a switch holds */
static int p_cfg_ncm = 6, n_attach, p_plain;    /* p_plain: no CarPlay configuration before the mode request */
static int64_t p_gone_at, p_again_at;
static int p_listed, p_config, p_enodev, p_sticks, p_refs, n_switch, n_ports, cancel_after;
static int64_t p_back_at;
static int64_t now_ms(void) { return g_now; }
static void sleep_ms(int ms) { g_now += ms; if (p_back_at && g_now >= p_back_at) p_enodev = p_back_at = 0;
    if (p_gone_at && g_now >= p_gone_at) p_listed = 0, p_gone_at = 0, g_changes++;
    if (p_again_at && g_now >= p_again_at) p_listed = 1, p_plain = 0, p_again_at = 0, g_changes++; }
enum { EARLY_NONE, EARLY_RUNS, EARLY_ON };
static int g_early;
enum { QUICK_NONE, QUICK_RESET, QUICK_RUNS, QUICK_HOLDS, QUICK_FAILED };
static int g_quick, g_quick_want;
static void rec_late(void) {}
static void cp_usb_qnx_mark(int step) { (void)step; }
enum { USB_REC_LISTED, USB_REC_OPENED, USB_REC_NEXT };
static int conn_get(void) { return 0; }
static void conn_put(void) {}
static int conn_renew(void) { g_changes++; return 0; }
static int recover_usb(int *s, int (*c)(void)) { (void)s; (void)c; return -1; }
static int still_dead(void) { return 0; }
static int still_unrecovered(int (*c)(void)) { (void)c; return 0; }
static int nothing_plugged_in(void) { return 0; }
static int restart_io_usb(void) { return -1; }
static int cp_iousb_restartable(void) { return 1; }
static void cp_ehci_log(const char *w) { (void)w; }
static void cp_ehci_log_chip(const char *w) { (void)w; }
static void cp_ehci_log_ports(const char *w) { (void)w; n_ports++; }
static void cp_ehci_pci_stock(void) {}
static void cp_ohci_rest(int r) { (void)r; }
static int same_dev(const usbd_device_instance_t *a, const usbd_device_instance_t *b) { return a->devno == b->devno; }
static int table_has(const usbd_device_instance_t *d) { return p_listed && d->devno == 1; }
static int pick_phone(usbd_device_instance_t *in, const usbd_device_instance_t *skip)
{
    if (!p_listed || skip) return 0;
    in->path = 1; in->devno = 1; in->config = p_config;
    return 1;
}
static struct qdev *q_attach(usbd_device_instance_t *in, int *err) { (void)in; *err = 0; p_refs++; n_attach++; return &g_q; }
static void q_put(struct qdev *q) { (void)q; p_refs--; }
static int q_control(struct qdev *q, int t, int r, int v, int i, uint8_t *b, int n, int ms)
{
    (void)q; (void)t; (void)v; (void)i; (void)b; (void)ms;
    if (r == CP_USB_SET_MODE && p_plain) p_gone_at = g_now + 50, p_again_at = g_now + 1300;   /* the car's times */
    return n;
}
static usbd_device_descriptor_t *usbd_device_descriptor(void *d, struct usbd_desc_node **n)
{ static usbd_device_descriptor_t dd = {0x05ac, 0x12a8, 6}; (void)d; (void)n; return &dd; }
static void *usbd_alloc(size_t n) { return calloc(1, n); }
static void usbd_free(void *p) { free(p); }
static int usbd_descriptor(void *d, int s, int t, int r, _uint8 idx, int l, uint8_t *b, size_t cap)
{ (void)d; (void)s; (void)t; (void)r; (void)l; (void)cap; if (p_enodev) return ENODEV; b[0] = 9; b[1] = 2; b[2] = 9; b[4] = 1; b[5] = idx + 1; return EOK; }
static int read_config_tree(struct qdev *q, int cfg, uint8_t *b, size_t cap, size_t *len)
{ (void)q; (void)cap; b[5] = (uint8_t)cfg; *len = 9; return 0; }      /* what libusbdi kept: reads for a gone phone, too */
static void parse_config(const uint8_t *b, size_t len, struct cfg_info *f)
{ (void)len; memset(f, 0, sizeof(*f)); f->value = b[5]; f->interfaces = 1; f->mux_out.mps = f->mux_in.mps = 512; }
static int has_mux(const struct cfg_info *f) { return f->value == p_cfg_ncm && !p_plain; }
static int has_ncm(const struct cfg_info *f) { return f->value == p_cfg_ncm && !p_plain; }
static int usbd_select_config(void *d, _uint8 v)
{ (void)d; if (++n_switch > 1000) { puts("FAIL: switches without end"); exit(1); } if (p_sticks && !p_enodev) p_config = v; return EOK; }
static char *str_err(int e) { return strerror(e); }
#define strerror str_err
static struct cp_usb *finish_open(struct qdev *q, struct cfg_info *f, const usbd_device_descriptor_t *dd, struct cp_usb_ncm **n)
{ (void)q; (void)f; (void)dd; (void)n; return &g_usb; }
"""
tail = r"""
static int cancelled(void) { return cancel_after && g_now >= cancel_after; }
static struct cp_usb *run(int config, int enodev, int sticks, int back_at, int cancel_at)
{
    g_now = 0; g_msg[0] = 0; n_switch = n_ports = p_refs = g_lost = 0; p_listed = 1;
    p_config = config; p_enodev = enodev; p_sticks = sticks; p_back_at = back_at; cancel_after = cancel_at;
    return cp_usb_qnx_open(30000, cancelled, NULL);
}
int main(void)
{
    assert(run(1, 0, 1, 0, 0) == &g_usb && n_switch == 1);                      /* a good phone: one switch */
    assert(run(6, 0, 1, 0, 0) == &g_usb && n_switch == 0);
    p_plain = 1;                                 /* asked for CarPlay, back 1.3 s later as the same device: no 3 s wait */
    assert(run(1, 0, 1, 0, 0) == &g_usb && n_switch == 1 && g_now >= 1300 && g_now <= 1300 + 250 + 250);
    p_plain = 1; n_attach = 0; p_sticks = 1; g_now = 0; p_listed = 1; p_config = 1; p_enodev = 0;
    p_cfg_ncm = 99;                              /* never has one: listed all the time after that, looked at every 3 s only */
    assert(!cp_usb_qnx_open(10000, cancelled, NULL) && n_attach >= 3 && n_attach <= 5);
    p_cfg_ncm = 6; p_plain = 0; p_gone_at = p_again_at = 0;
    assert(!run(1, 0, 0, 0, 0) && g_now >= 30000 && g_now < 31000 && p_refs == 0 && n_ports);  /* back in 1 each time */
    assert(!run(1, 0, 0, 0, 5000) && g_now < 6000 && p_refs == 0);              /* and Disconnect meanwhile */
    assert(!run(1, 1, 1, 0, 0) && n_switch == 0 && g_now >= 30000 && g_now < 31000 && p_refs == 0);   /* listed, but gone */
    assert(strstr(g_msg, "does not answer"));
    assert(!run(1, 1, 1, 0, 3000) && g_now < 4000 && p_refs == 0);
    assert(run(1, 1, 1, 8000, 0) == &g_usb && n_switch == 1 && g_now < 16000);  /* it answers again after 8 s */
    p_listed = 0; g_now = 0; n_ports = 0; cancel_after = 0;                     /* none plugged in */
    assert(!cp_usb_qnx_open(2000, cancelled, NULL) && g_now >= 2000 && g_now < 3000 && strstr(g_msg, "no iPhone") && n_ports == 2);
    puts("ok");
    return 0;
}
"""
code = head + take(r"^static void wait_change\(") + take(r"^static int read_config_raw\(") + take(r"^static (?:int|void) scan_configs\(") + take(r"^struct cp_usb \*cp_usb_qnx_open\(") + tail
with tempfile.TemporaryDirectory() as tmp:
    c, exe = Path(tmp) / "t.c", Path(tmp) / "t"
    c.write_text(code)
    subprocess.run(["cc", "-std=gnu99", "-Wall", "-Wno-unused", "-Werror", "-fsanitize=address,undefined", c, "-o", exe], check=True)
    sys.exit(subprocess.run([exe], timeout=30).returncode)
