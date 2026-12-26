"""Run the stretch's set-up (src/cic/l1_quad.c) with a made-up libgf and engine: its video memory goes back when the engine
cannot be used, and that is not tried again; it stays when the engine works, and when it hangs, as it may still write then.
argv[1]: another l1_quad.c."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys
import tempfile

CPL = Path(__file__).resolve().parents[1]
quad = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else CPL / "src/cic/l1_quad.c"
code = r"""
#include <stdarg.h>
#include "cic/rgb_mailbox.c"
#include QUAD
#include "cic/cpl_plan.h"
#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); exit(1); } } while (0)
enum cp_log_level cp_log_threshold = CP_LOG_INFO;
const struct cpl_picture *cpl_plan(void) { return NULL; }                      /* not called here */
void cp_log(enum cp_log_level l, const char *t, const char *f, ...) { (void)l; (void)t; (void)f; }
#define VRAM (64u << 20)
#define VRAM_CPU 0x10000000u
static uint32_t *vram;
static struct surf { unsigned off, len, w, h; int zone; } g_surf[64];
static const unsigned k_zone_mb[8] = {0, 20, 12, 0, 0, 0, 17, 0};
static int g_zone, g_ctx, g_count, g_room = 4000, g_flushes;
static enum { WORKS, HANGS, OTHER_DRIVER, LOSES } g_eng;
static uint32_t g_list[4096], g_regs[0x400], g_color;
static int f_dev(gf_handle *d, const char *n, void *i) { *d = &g_zone; return 0; }
static int f_zone(gf_handle d, int z) { g_zone = z; return 0; }
static int f_mem(gf_handle d, unsigned *i) { return 0; }
static void f_free(gf_handle h) { ((struct surf *)h)->len = 0; }
static int f_create(gf_handle *out, gf_handle dev, int w, int h, unsigned f, void *p, unsigned fl)
{
    unsigned len = (unsigned)w * (unsigned)h * 4, at = 4u << 20, z, i, j;
    for (z = 1; z < (unsigned)g_zone; z++) at += k_zone_mb[z] << 20;
    for (i = 0; i < 64 && g_surf[i].len; i++) ;
    CHECK(i < 64);
    for (z = at, j = 0; j < 64; j++)
        if (g_surf[j].len && g_surf[j].zone == g_zone && g_surf[j].off + g_surf[j].len > z) z = g_surf[j].off + g_surf[j].len;
    g_surf[i] = (struct surf){z, len, (unsigned)w, (unsigned)h, g_zone};
    if (z + len > at + (k_zone_mb[g_zone] << 20)) g_surf[i].off = VRAM;     /* full: system memory, and rc 0 */
    *out = &g_surf[i];
    return 0;
}
static void f_info(gf_handle h, void *info)
{
    struct surf *s = h; lp_surface_info *o = info;
    memset(o, 0, sizeof *o);
    o->sid = (unsigned)(s - g_surf) + 100; o->w = s->w; o->h = s->h; o->format = Q_ARGB8888; o->stride = s->w * 4;
    o->paddr_lo = VRAM_CPU + s->off;
}
static volatile uint32_t *f_map(uint64_t pa, uint32_t len) { return vram + (pa - VRAM_CPU) / 4; }
static int f_ctx(gf_handle *c) { *c = &g_ctx; return 0; }
static int f_ctx_surf(gf_handle c, gf_handle s) { return 0; }
static void f_ctx_int(gf_handle c, int v) { }
static void f_color(gf_handle c, unsigned v) { g_color = v; }
static int f_begin(gf_handle c) { return 0; }
static void f_end(gf_handle c) { }
static int f_list(gf_handle c, struct l1q_list *l) { l->base = g_list; l->count = &g_count; l->room = &g_room; return 0; }
static void put(uint32_t w) { g_list[g_count++] = w; g_room--; }
static int f_blit2(gf_handle c, gf_handle src, gf_handle dst, int x1, int y1, int x2, int y2, int dx, int dy)
{
    struct surf *s = src, *d = dst;
    put(0xf101010cu); put(0); put(g_eng == OTHER_DRIVER ? 0x0f000000u : 0x0f440000u);
    put(s->off); put(s->w); put((uint32_t)(y1 << 16 | x1)); put(d->off); put(d->w); put(0);
    put((uint32_t)(y2 + 1) << 16 | (uint32_t)(x2 + 1));
    return 0;
}
static int g_mark;
static int f_rect(gf_handle c, int x1, int y1, int x2, int y2) { g_mark = 1; return 0; }
static int f_flush(gf_handle c)              /* of what is drawn only the marker is looked at here */
{
    g_flushes++;
    if (g_eng == HANGS) g_regs[0] = 40u << 15 | 1u;
    if (g_eng == HANGS || g_eng == LOSES) g_mark = 0;
    if (g_mark) *mark_px() = g_color << 8 | g_color >> 24;
    g_mark = g_count = 0; g_room = 4000;
    return 0;
}
static int surfs(void) { int i, n = 0; for (i = 0; i < 64; i++) n += g_surf[i].len != 0; return n; }
static void wait_for(void) { int i; for (i = 0; i < 1200 && l1_quad_preparing(); i++) usleep(10000); CHECK(!l1_quad_preparing()); }
int main(int argc, char **argv)
{
    static uint32_t mailbox[1024];
    struct cpr_bar b = {VRAM_CPU, 0x40000000u, VRAM, 1};
    int n, i;
    g_eng = atoi(argv[1]);
    vram = calloc(1, VRAM);
    g_regs[0] = 64u << 15 | 0x1000u;             /* idle */
    l1q_test_gctr = g_regs; l1q_test_list = f_list; l1q_test_map = f_map;
    g_l1qapi = (struct l1q_api){f_dev, f_zone, f_mem, f_info, f_free, f_create, f_ctx, f_ctx_surf, f_ctx_int, f_color, f_begin,
                                f_blit2, f_rect, f_flush, f_end};
    cpr_test_inject(mailbox, 0x8000000u, &b);
    l1_quad_start();
    wait_for();
    CHECK(l1_quad_ready() == (g_eng == WORKS) && g_flushes > 0);
    CHECK(surfs() == (g_eng == WORKS || g_eng == HANGS ? 5 : 0));
    n = g_flushes;
    for (i = 0; i < 3; i++) {                    /* CarPlay is opened again */
        CHECK(l1_quad_start() == (g_eng == WORKS));
        wait_for();
    }
    CHECK(g_flushes == n && surfs() == (g_eng == WORKS || g_eng == HANGS ? 5 : 0));
    fflush(stdout);
    _exit(0);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    c, exe = Path(tmp) / "t.c", Path(tmp) / "t"
    c.write_text(code)
    subprocess.run(["cc", "-O1", "-w", "-D_GNU_SOURCE", f'-DQUAD="{quad}"', f"-I{CPL / 'src'}", f"-I{CPL / 'src/cic'}",
                    f"-I{CPL / 'src/common'}", c, "-o", exe, "-lpthread", "-lm", "-ldl"], check=True)

    def run(case):
        d = Path(tmp) / case[0]
        d.mkdir()
        return subprocess.run([exe, case[0]], cwd=d, capture_output=True, text=True, timeout=60)

    cases = [("0", "works"), ("1", "hangs"), ("2", "another driver"), ("3", "draws nothing")]
    bad = 0
    with ThreadPoolExecutor() as pool:
        for case, r in zip(cases, pool.map(run, cases)):
            if r.returncode:
                bad = 1
                print("FAILED", case[1], r.returncode, r.stdout.strip())
    print("failed" if bad else "ok")
    sys.exit(bad)
