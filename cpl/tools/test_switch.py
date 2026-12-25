"""Run the phone switch's order of things and its time limits (src/plugin/cpl_switch.h) with made-up inputs."""
from pathlib import Path
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / "src/plugin"
code = r"""
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "cpl_switch.h"
static CplSwitchIn in(long now, int quiet, int cable, int session, int via, int here) {
    CplSwitchIn i; i.now = now; i.quiet = quiet; i.cooled = 1; i.cable = cable; i.session = session; i.via = via; i.here = here;
    return i;
}
static int tick(CplSwitch* s, CplSwitchIn i) { return cpl_switch_tick(s, &i); }
static CplSwitch calling() {
    CplSwitch s; cpl_switch_begin(&s, 1, 0, 0);
    assert(tick(&s, in(1000, 1, 0, 0, 0, 0)) == CPL_SW_POST); cpl_switch_connected(&s, 2000); assert(s.st == CPL_SW_CALLING);
    return s;
}
int main() {
    CplSwitch s;
    cpl_switch_begin(&s, 1, 0, 0);   /* waits while the old session closes, then connects, then the phone is here */
    assert(tick(&s, in(1000, 0, 0, 1, 2, 0)) == CPL_SW_NONE);
    assert(tick(&s, in(9000, 1, 0, 0, 0, 0)) == CPL_SW_POST && s.st == CPL_SW_POSTED);
    assert(tick(&s, in(10000, 1, 0, 0, 0, 0)) == CPL_SW_NONE);
    cpl_switch_connected(&s, 11000);
    assert(tick(&s, in(12000, 0, 0, 1, 0, 0)) == CPL_SW_NONE);   /* the way not chosen yet */
    assert(tick(&s, in(40000, 0, 1, 1, 2, 0)) == CPL_SW_NONE);   /* a cable put in later: the session stays wireless */
    assert(tick(&s, in(41000, 0, 0, 1, 2, 1)) == CPL_SW_DONE && s.st == CPL_SW_IDLE);
    assert(tick(&s, in(99000, 0, 0, 1, 2, 0)) == CPL_SW_NONE);
    cpl_switch_begin(&s, 1, 0, 0); assert(tick(&s, in(CPL_SW_CLOSE_MS + 1, 0, 0, 0, 0, 0)) == CPL_SW_FAIL_CLOSING && s.st == CPL_SW_IDLE);
    cpl_switch_begin(&s, 1, 0, 0); assert(tick(&s, in(1000, 1, 1, 0, 0, 0)) == CPL_SW_FAIL_CABLE);
    cpl_switch_begin(&s, 1, 0, 0); tick(&s, in(1000, 1, 0, 0, 0, 0));
    assert(tick(&s, in(1001 + CPL_SW_POST_MS, 1, 0, 0, 0, 0)) == CPL_SW_FAIL_HMI);
    s = calling(); assert(tick(&s, in(3000, 0, 1, 1, 1, 0)) == CPL_SW_FAIL_CABLE);
    s = calling(); assert(tick(&s, in(3000, 0, 0, 1, 1, 0)) == CPL_SW_FAIL_DONGLE);
    /* the session refused to start, or ended before the phone came: not "the phone did not answer", also when late */
    s = calling(); assert(tick(&s, in(3000, 0, 0, 0, 0, 0)) == CPL_SW_FAIL_START && s.st == CPL_SW_IDLE);
    s = calling(); assert(tick(&s, in(2001 + CPL_SW_CALL_MS, 1, 0, 0, 0, 0)) == CPL_SW_FAIL_START);
    s = calling(); assert(tick(&s, in(2001 + CPL_SW_CALL_MS, 0, 0, 1, 2, 0)) == CPL_SW_FAIL_REACH && s.st == CPL_SW_IDLE);
    /* the same phone on the cable again: not before the port has settled, and nobody is called */
    cpl_switch_begin(&s, 0, 1, 0);
    CplSwitchIn i = in(1000, 1, 1, 0, 0, 0); i.cooled = 0; assert(cpl_switch_tick(&s, &i) == CPL_SW_NONE);
    i.cooled = 1; assert(cpl_switch_tick(&s, &i) == CPL_SW_POST);
    cpl_switch_connected(&s, 2000); assert(s.st == CPL_SW_IDLE);
    /* the wireless session once more, and an iPhone is put on the cable while it closes: that one, not no session at all */
    cpl_switch_begin(&s, 1, 1, 0);
    i = in(1000, 1, 1, 0, 0, 0); i.cooled = 0; assert(cpl_switch_tick(&s, &i) == CPL_SW_NONE && !s.wireless);
    i.cooled = 1; assert(cpl_switch_tick(&s, &i) == CPL_SW_POST);
    puts("ok"); return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    main = Path(tmp) / "main.cpp"
    main.write_text(code)
    exe = Path(tmp) / "test"
    subprocess.run(["c++", "-Wall", "-Wextra", "-Werror", f"-I{src}", main, "-o", exe], check=True)
    subprocess.run([exe], check=True)
