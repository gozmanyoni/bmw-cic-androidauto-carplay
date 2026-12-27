"""The automatic Connects after USB hangs (src/cic/usb_again.h), replayed with the seven sessions of the drive of
26 December 2026, and where the plugin counts them."""
from pathlib import Path
import re
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / "src"
code = r"""
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "usb_again.h"
/* The sessions one after the other: how long each had its picture (-1: none) when USB hung. As cp_poll_thread and the
 * auto-open thread do it. Returns how many hangs in a row were followed by a Connect. */
static int replay(const long *shown, int n)
{
    int agains = 0, i;
    for (i = 0; i < n; i++) {
        agains = cpl_usb_agains_now(agains, shown[i]);
        if (shown[i] < 0 || agains >= CPL_USB_AGAIN_MAX)
            break;
        agains++;
    }
    return i;
}
int main(void)
{
    /* plugin.log and cicplay.log: first picture to end, ms */
    static const long drive[7] = {162400, 274100, 346700, 242900, 79600, 8100, 174400};
    static const long quick[5] = {8000, 8000, 59999, 8000, 8000}, minute[5] = {8000, 8000, 8000, 60000, 8000};
    assert(CPL_USB_AGAIN_MAX == 3);
    assert(replay(drive, 7) == 7);                          /* hangs 6 and 7, too */
    assert(replay(quick, 5) == 3 && replay(minute, 5) == 5);
    assert(cpl_usb_agains_now(3, -1) == 3 && cpl_usb_agains_now(3, 0) == 3);
    /* still listed at the hang: 3 s and the display closed; the usual cooldown only while it is not */
    assert(cpl_usb_again_go(1, 2999, -1, 0) == 0 && cpl_usb_again_go(1, 3000, -1, 0) == 1);
    assert(cpl_usb_again_go(1, 4999, -1, 1) == 0 && cpl_usb_again_go(1, 5000, -1, 1) == 1);
    assert(cpl_usb_again_go(2, 2000, 999, 0) == 0 && cpl_usb_again_go(2, 2000, 1000, 0) == 1);
    assert(cpl_usb_again_go(2, 4999, 1000, 1) == 0 && cpl_usb_again_go(2, 5000, 1000, 1) == 1);
    assert( cpl_usb_again_go(2, 9000, -1, 0) == 0);
    assert(cpl_usb_again_go(1, 30001, 5000, 0) == -1 && cpl_usb_again_go(2, 30001, 5000, 0) == -1);
    /* the quick recovery: as soon as the display is closed */
    assert(cpl_usb_again_go(3, 499, -1, 0) == 0 && cpl_usb_again_go(3, 500, -1, 0) == 1 && cpl_usb_again_go(3, 4999, -1, 1) == 0);
    assert(cpl_usb_again_go(3, 30001, -1, 0) == -1);
    return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    (Path(tmp) / "t.c").write_text(code)
    subprocess.run(["cc", "-std=gnu99", "-Wall", "-Wextra", "-Werror", f"-I{src / 'cic'}", f"{tmp}/t.c", "-o", f"{tmp}/t"], check=True)
    subprocess.run([f"{tmp}/t"], check=True)

# Connect pressed by the user starts the count again; the automatic one, a switch and a changed setting do not.
hmi = (src / "plugin/cpl_hmi.cpp").read_text()
connect = re.search(r"^static int do_connect\(void\* app, int automatic\) \{\n.*?^\}\n", hmi, re.S | re.M).group(0)
assert "if (!automatic && !g_sw_connecting) g_usb_agains = 0;" in connect
assert len(re.findall(r"g_usb_agains\s*=[^=]", hmi)) == 3   # its start, the session's end, do_connect
print("ok")
