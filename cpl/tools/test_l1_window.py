"""Run L1's window (window_calc, window_for_picture_locked of src/cic/l1_layer.c): a small picture that is shown unstretched is
cut and centred in both directions, everything else as wide and high as it was. argv[1]: another l1_layer.c."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1] / "src/cic/l1_layer.c"
src = path.read_text()


def take(start):
    m = re.search(start + r"[^;{]*\n\{\n.*?\n\}\n", src, re.S | re.M)
    assert m, start
    return m.group(0)


calc, pick = take(r"^static void window_calc\("), take(r"^static void window_for_picture_locked\(")
call = "window_for_picture_locked(idx, ycc)" if "int idx" in pick else "window_for_picture_locked(ycc)"
code = r"""
#undef NDEBUG
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define LOGI(t, ...) (void)0
#define L1_W 1280u
#define L1_H 480u
#define L1_NSURF 3
#define CPR_YCC_VALID 1u
#define CPR_YCC_W(y) ((unsigned)(y) >> 16)
#define L1_WS_FULL (((uint32_t)(L1_H - 1) << 16) | (uint32_t)L1_W)
static struct { uint32_t win_wp, win_ws, sps_wh, offer_wh; int mirror, quad; } L1S;
""" + calc + pick + r"""
#define WH(w, h) ((uint32_t)(w) << 16 | (h))
static int is(int quad, int mirror, uint32_t offer, uint32_t sps, int idx, unsigned dsp_w, unsigned x, unsigned y, unsigned w, unsigned h)
{
    uint32_t ycc = dsp_w ? dsp_w << 16 | CPR_YCC_VALID : 0;
    L1S.quad = quad; L1S.mirror = mirror; L1S.offer_wh = offer; L1S.sps_wh = sps; L1S.win_wp = L1S.win_ws = 0;
    (void)idx;
    """ + call + r""";
    if (L1S.win_wp == WH(y, x) && L1S.win_ws == WH(h - 1, w)) return 1;
    printf("FAIL: at %u,%u %ux%u, not %u,%u %ux%u\n", L1S.win_wp & 0xffff, L1S.win_wp >> 16, L1S.win_ws & 0xffff,
           (L1S.win_ws >> 16) + 1, x, y, w, h);
    return 0;
}
int main(void)
{
    int ok = 1;
    ok &= is(0, 0, WH(1280, 480), WH(1280, 480), 0, 1280, 0, 0, 1280, 480);      /* Sharp */
    ok &= is(1, 0, WH(800, 320), WH(800, 320), 3, 1280, 0, 0, 1280, 480);        /* Balanced, stretched */
    ok &= is(1, 0, WH(800, 320), WH(800, 320), 0, 800, 240, 80, 800, 320);       /* and not: small, in the middle */
    ok &= is(1, 0, WH(800, 320), 0, 0, 800, 240, 80, 800, 320);                  /* before the SPS */
    ok &= is(1, 0, WH(720, 240), WH(720, 240), 1, 720, 280, 120, 720, 240);      /* Smooth */
    ok &= is(1, 0, WH(720, 240), WH(720, 240), 1, 0, 280, 120, 720, 240);        /* a DSP that reports no width */
    ok &= is(1, 1, WH(800, 320), WH(1040, 480), 0, 1040, 120, 0, 1040, 480);     /* screen mirroring */
    ok &= is(0, 1, WH(1280, 480), WH(1040, 480), 0, 1040, 120, 0, 1040, 480);
    puts(ok ? "ok" : "failed");
    return !ok;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    c, exe = Path(tmp) / "t.c", Path(tmp) / "t"
    c.write_text(code)
    subprocess.run(["cc", "-std=gnu99", "-Wall", "-Wno-unused", "-Werror", c, "-o", exe], check=True)
    sys.exit(subprocess.run([exe]).returncode)
