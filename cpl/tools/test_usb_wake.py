"""The attempt to heal a hang (cp_ehci_fast_unwedge's steps in src/cic/usb_recover_qnx.c: fast_section, fast_wake) on a made-up
EHCI with a phone that sleeps once no SOF has come for 3 ms: the first SOF it gets while asleep and not suspended by the
host is a disconnect. The phone has to end up awake, connected and with the lists on, in the times USB asks for."""
from pathlib import Path
import re
import subprocess
import tempfile

src = (Path(__file__).resolve().parents[1] / "src/cic/usb_recover_qnx.c").read_text()


def take(start):
    m = re.search(r"^" + start + r"[^;{]*\n\{\n.*?\n\}\n", src, re.S | re.M)
    assert m, start
    return m.group(0)


defs = "\n".join(re.findall(r"^#define (?:(?:USB|FR|CTRL|PERIODIC|ASYNC|CONFIG|PORT|CMD|STS|FAST|WAKE)\w*) .*$", src, re.M))
defs = "\n".join(d for d in defs.split("\n") if "FAST_NS" not in d)
enum = re.search(r"^enum \{ FAST_LIGHT.*$", src, re.M).group(0)
struct = re.search(r"^struct fast \{.*?^\};\n", src, re.S | re.M).group(0)
funcs = "".join(take(f) for f in (
    r"static int fast_poll\(", r"static void port_set\(", r"static const char \*fast_check\(", r"static void fast_start\(",
    r"static void fast_wake\(", r"static void fast_stop\(", r"static void fast_reset\(", r"static void fast_section\("))
code = """#undef NDEBUG
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
""" + defs + r"""
/* time in us; the controller at operational word 0 (op), HCCPARAMS at word 2 is not told apart from USBINTR's */
static uint64_t now_us;
static uint32_t reg[64];
enum { OP = 8 };
static int wedged, asleep, lost, halted_suspend, stays_wedged_port, leaves;
static uint64_t last_sof, t_suspend, t_resume, t_end, t_lists, t_awake;
static uint64_t ns(void) { return now_us * 1000; }
#define FAST_NS() ns()
#define cp_cycles_diff(a, b) ((a) - (b))
static uint32_t port_want;                     /* bits written and not taken yet */
static uint64_t t_want;
static void step(void)
{
    uint32_t *p = &reg[OP + PORTSC], *cmd = &reg[OP + USBCMD], *sts = &reg[OP + USBSTS];
    int run = *cmd & CMD_RS;
    now_us++;
    if (run) *sts &= ~STS_HALTED; else if (now_us % 200 == 0) *sts |= STS_HALTED;
    if (!wedged && (*sts & STS_HALTED) == 0) { if (*cmd & CMD_ASE) *sts |= STS_ASS; else *sts &= ~STS_ASS; }
    if ((port_want & PORT_SUSPENDED) && !(*p & PORT_SUSPENDED) && !stays_wedged_port && ((halted_suspend && !wedged) || (run && !wedged && now_us - t_want > 100))) {
        *p |= PORT_SUSPENDED; port_want = 0; if (!t_suspend) t_suspend = now_us;
    }
    /* SOFs */
    if (run && !wedged && !(*sts & STS_HALTED) && now_us % 125 == 0) {
        if (!(*p & PORT_SUSPENDED)) {
            if (asleep && (*p & PORT_ENABLED)) { *p &= ~(PORT_CONNECTED | PORT_ENABLED); *p |= 0xa; lost = 1; }
            last_sof = now_us;
        }
    }
    if (now_us - last_sof > 3000 && !asleep) asleep = 1;
    if (leaves && asleep && (*p & PORT_SUSPENDED) && now_us - t_suspend > 5000) *p = (*p & ~(PORT_CONNECTED | PORT_ENABLED | PORT_SUSPENDED)) | 2;
    if (t_end && (*p & PORT_RESUME) && now_us - t_end > 300) { *p &= ~(PORT_RESUME | PORT_SUSPENDED); asleep = 0; last_sof = t_awake = now_us; }
}
static uint32_t EHCI_RD(volatile uint32_t *r, unsigned i) { (void)r; step(); return reg[i]; }
static void EHCI_WR(volatile uint32_t *r, unsigned i, uint32_t v)
{
    (void)r; step();
    if (i == OP + PORTSC) {
        uint32_t *p = &reg[i];
        assert(!(v & PORT_CHANGES));                           /* no change is answered for io-usb */
        assert((v & PORT_POWER) && !(v & (PORT_RESET | PORT_OWNER)));
        if (v & PORT_SUSPENDED && !(*p & PORT_SUSPENDED)) { assert(*p & PORT_ENABLED); if (!port_want) t_want = now_us; port_want = PORT_SUSPENDED; }
        if ((v & PORT_RESUME) && !(*p & PORT_RESUME)) { assert(*p & PORT_SUSPENDED); assert(now_us - t_suspend >= 10000); *p |= PORT_RESUME; t_resume = now_us; }
        if (!(v & PORT_RESUME) && (*p & PORT_RESUME)) { assert(now_us - t_resume >= 20000 && !(reg[OP + USBSTS] & STS_HALTED)); t_end = now_us; }
        return;
    }
    if (i == OP + USBCMD) {
        if (v & CMD_LHCRST) { assert(reg[OP + USBSTS] & STS_HALTED); wedged = 0; reg[OP + USBINTR] = 0; reg[OP + ASYNCLISTADDR] = 0; v &= ~CMD_LHCRST; }
        if ((v & CMD_ASE) && !(reg[i] & CMD_ASE)) t_lists = now_us;
    }
    reg[i] = v;
}
static void sleep_ms(int ms) { int k; for (k = 0; k < ms * 1000; k++) step(); }
""" + enum + "\n" + struct + funcs + r"""
static struct fast f;
static uint32_t token = 0x04008d80;
static void hang(uint32_t ms)
{
    memset(reg, 0, sizeof reg); memset(&f, 0, sizeof f);
    now_us = 1000000; wedged = 1; asleep = lost = halted_suspend = stays_wedged_port = leaves = 0; port_want = 0;
    t_suspend = t_resume = t_end = t_lists = t_awake = 0; last_sof = now_us;
    reg[OP + USBCMD] = 0x10031; reg[OP + USBSTS] = 0xe008; reg[OP + USBINTR] = 0x33; reg[OP + CONFIGFLAG] = 1;
    reg[OP + PERIODICLISTBASE] = 0x1000; reg[OP + ASYNCLISTADDR] = 0x2000; reg[OP + PORTSC] = 0x1005;
    f.r = reg; f.op = OP; f.ports = 2; f.at = 0x2000; f.tok = token; f.token = &token; f.head = 0x3000; f.todo = FAST_LIGHT;
    f.suspend_us = f.resume_us = -1;
    sleep_ms((int)ms);
}
static void good(void)
{
    assert(!f.refused && f.did && !f.woken && !lost && !asleep && !wedged);
    assert(t_lists - t_awake >= 10000 && t_lists - t_suspend < 70000);
    assert((reg[OP + USBCMD] & 0x31) == 0x31 && reg[OP + USBINTR] == 0x33 && reg[OP + PORTSC] == 0x1005);
    assert(reg[OP + ASYNCLISTADDR] == 0x3000 && reg[OP + PERIODICLISTBASE] == 0x1000);
}
int main(void)
{
    int k;
    for (k = 0; k < 2; k++) {                                   /* it takes the suspend while halted, or once it runs */
        hang(400); halted_suspend = k; fast_section(&f); fast_wake(&f);
        if (k) good(); else printf("suspend only once it runs: %s\n", lost ? "the phone is lost to the first SOF" : "fine"), assert(lost || !f.woken);
        hang(1); halted_suspend = k; fast_section(&f); fast_wake(&f); good();   /* a phone that is still awake */
    }
    hang(400); stays_wedged_port = 1; fast_section(&f); fast_wake(&f);          /* never suspended: all goes on for io-usb */
    assert(f.woken && (reg[OP + USBCMD] & 0x31) == 0x31 && reg[OP + USBINTR] == 0x33);
    hang(400); halted_suspend = 1; leaves = 1; fast_section(&f); fast_wake(&f);
    assert(f.woken && !t_resume && (reg[OP + USBCMD] & 0x31) == 0x31 && reg[OP + USBINTR] == 0x33);
    hang(400); reg[OP + PORTSC] = 0x1003; fast_section(&f); assert(f.refused && !f.did && wedged);
    hang(400); reg[OP + ASYNCLISTADDR] = 0x2100; fast_section(&f); assert(f.refused && !f.did && wedged);
    puts("ok");
    return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    c, exe = Path(tmp) / "t.c", Path(tmp) / "t"
    c.write_text(code)
    subprocess.run(["cc", "-std=gnu99", "-Wall", "-Wno-unused", "-Wno-misleading-indentation", "-Werror", "-fsanitize=address,undefined", c, "-o", exe], check=True)
    subprocess.run([exe], check=True, timeout=30)
