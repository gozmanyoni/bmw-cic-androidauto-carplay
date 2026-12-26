#!/usr/bin/env python3
"""The rules for found HmiMain addresses, on the PC: when CPPlugin uses them (cpl_hmi_auto.h, run here on a made-up
HmiMain) and when the installer keeps them (cpl_find_hmi, run here with stand-ins for hmifind and dspload)."""
import itertools
import os
import re
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CPP = r'''
#undef NDEBUG
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#define CPL_HMI_AUTO_ON "findhmi.on"
#define CPL_HMI_AUTO_FILE "hmi_auto.bin"
#define CPL_HMI_AUTO_MARK "hmi_auto.run"
#define CPL_HMI_AUTO_MARK_NEW "hmi_auto.run.new"
static long now = 1000; static long mono_ms() { return now; }
static std::string said; static void clog(const char* s) { said += s; said += "\n"; }
static void clog_val(const char* s, int) { clog(s); }
static unsigned put_str(char* o, unsigned n, const char* s) { while (*s) o[n++] = *s++; o[n] = 0; return n; }
static int file_exists(const char* p) { return access(p, 0) == 0; }
static unsigned core[3]; static void auto_core_id(unsigned* id) { memcpy(id, core, sizeof core); }
#include "tui_key_scan.h"
#include "iba_profiles.h"
static const IbaProfile* g_iba_profile = 0;
static unsigned char hmi[0x40000];           /* text 0x08040000..0x08060000, data ..0x08080000 */
static const unsigned char* at(unsigned a) { assert(a >= 0x08040000u && a < 0x08080000u); return hmi + (a - 0x08040000u); }
#define HA_PTR(a) at((unsigned)(a))
static int rd(unsigned a, void* o, unsigned n) { if (a < 0x08040000u || a > 0x08080000u - n) return 0; memcpy(o, hmi + (a - 0x08040000u), n); return 1; }
#define HA_READ(fd, a, o, n) rd((unsigned)(a), o, n)
#define open(p, ...) open(!strncmp(p, "/proc/", 6) ? "/dev/null" : p, ##__VA_ARGS__)
static unsigned put_int(char* o, unsigned n, int v) { return n + snprintf(o + n, 12, "%d", v); }
static int g_hmi_tid = 4;
#include "cpl_hmi_auto.h"
static void w32(unsigned o, unsigned v) { for (int i = 0; i < 4; ++i) hmi[o + i] = v >> 8 * i; }
static HmiAuto r;
static void seal() { r.fnv = hmi_auto_fnv(&r, sizeof r - sizeof r.fnv); }
static void put(const char* p, const void* d, unsigned n) { FILE* f = fopen(p, "wb"); assert(f); fwrite(d, 1, n, f); fclose(f); }
/* the threads' units, as on a CIC: {list, count}; the HMI thread's (4) is a class with CHmiProcUnit as its first base */
enum { LIST = 0x08070000, UNIT = 0x08071000, APPV = 0x08078000, TI = 0x08078100, APPTI = 0x08078200 };
static void w(unsigned a, unsigned v) { w32(a - 0x08040000u, v); }
static void unit(unsigned at, unsigned vptr, unsigned tid, unsigned exec) { w(at, vptr); w(at + 4, tid); w(at + 0x3c8, exec); }
static void put_units() {
    memset(hmi + 0x30000, 0, 0x10000); memset(hmi + (r.addr[HA_UNITS] - 0x08040000u), 0, 32);
    w(r.addr[HA_UNITS], LIST); w(r.addr[HA_UNITS] + 4, 3); w(r.addr[HA_UNIT_VPTR] - 4, TI);
    w(APPV - 4, APPTI); w(APPTI + 12, 2); w(APPTI + 16, TI); w(APPTI + 20, 2);
    w(LIST, UNIT); w(LIST + 4, UNIT + 0x1000); w(LIST + 8, UNIT + 0x2000);
    unit(UNIT, APPV, 4, r.addr[HA_EXEC_VPTR]); unit(UNIT + 0x1000, r.addr[HA_UNIT_VPTR], 5, r.addr[HA_EXEC_VPTR]);
}
static void hmimain() {
    for (unsigned i = 0; i < sizeof hmi; ++i) hmi[i] = (unsigned char)(i * 7 + (i >> 8));
    memcpy(hmi, "\177ELF\1\1", 6); w32(28, 52); hmi[42] = 32; hmi[43] = 0; hmi[44] = 2; hmi[45] = 0;
    unsigned ph[16] = {1, 0, 0x08040000, 0, 0x20000, 0x20000, 5, 0, 1, 0x20000, 0x08060000, 0, 0x10000, 0x20000, 6, 0};
    for (int i = 0; i < 16; ++i) w32(52 + 4 * i, ph[i]);
    memset(&r, 0, sizeof r);
    r.magic = HMI_AUTO_MAGIC; r.version = HMI_AUTO_VERSION; r.size = sizeof r; r.text_len = 0x20000; r.data_len = 0x10000;
    r.sym_addr = 0x08040200; r.sym_len = 0x4000; strcpy(r.name, "B9999-1");
    for (unsigned i = 0; i < HA_N; ++i) {
        int code = i < HA_NCODE || i == HA_COMMIT || i == HA_DRAW_BEGIN || i == HA_DRAW_END;
        r.addr[i] = (code ? 0x08050000 : 0x08061000) + 64 * i;
    }
    put_units();
    w32(r.addr[HA_EXEC_VPTR] + 20 - 0x08040000, r.addr[HA_EXEC_LOOP]);
    for (unsigned i = 0; i < HA_NCODE; ++i) memcpy(r.sig[i], at(r.addr[i]), 32);
    r.sym_fnv = hmi_auto_fnv(at(r.sym_addr), r.sym_len);
    seal();
}
/* a CIC start in a process of its own: what() returns 0 if all is as it should be */
static void cic(const char* name, int (*what)()) {
    fflush(0);
    pid_t p = fork();
    if (!p) { int bad = what(); fflush(0); if (bad) fprintf(stderr, "%s: line %d\n%s", name, bad, said.c_str()); _exit(bad != 0); }
    int st; waitpid(p, &st, 0); if (st) { fprintf(stderr, "FAILED %s\n", name); exit(1); }
}
#define NEED(x) do { if (!(x)) return __LINE__; } while (0)
static unsigned mark() { unsigned m[4] = {0, 0, 0, 0}; FILE* f = fopen(CPL_HMI_AUTO_MARK, "rb"); if (!f) return 0; size_t n = fread(m, 1, 16, f); fclose(f); return n == 16 ? m[0] : 1; }
static void fresh() { unlink(CPL_HMI_AUTO_MARK); unlink(CPL_HMI_AUTO_MARK_NEW); put(CPL_HMI_AUTO_ON, "1\n", 2); put(CPL_HMI_AUTO_FILE, &r, sizeof r); }
static int refused() { NEED(!hmi_auto_try() && !g_iba_auto && !g_iba_profile); return 0; }
static int refused_unmarked() { NEED(!refused() && !mark()); return 0; }
static int blocked() { NEED(!refused() && said.find("hmiauto.blocked") != std::string::npos); NEED(!hmi_auto_try()); return 0; }
static int tries_and_dies() {                 /* wrong addresses: HmiMain ends at the first call */
    NEED(!mark()); NEED(hmi_auto_try() && g_iba_auto && g_iba_profile == &g_ha_prof && mark() == HA_TRYING);
    NEED(g_ha_prof.xlat[HA_BUILD].from == 0x08b9d308UL && g_ha_prof.xlat[HA_BUILD].to == r.addr[HA_BUILD]);
    _exit(0);
}
static int works() {
    NEED(hmi_auto_try() && mark() == HA_TRYING);
    now += HA_SETTLE_MS; hmi_auto_settle(0); NEED(mark() == HA_TRYING);
    now += 1; NEED(hmi_auto_due()); hmi_auto_settle(0); NEED(mark() == HA_RAN && !hmi_auto_due());
    NEED(hmi_auto_use(HG_CONNECT) && mark() == HA_RAN);          /* proven: no mark again */
    NEED(hmi_auto_use(HG_SHOW) && mark() == HA_TRYING);          /* the next step has its own */
    now += HA_SETTLE_MS + 1; hmi_auto_settle(0); NEED(mark() == HA_RAN);
    NEED(hmi_auto_use(HG_SHOW) && mark() == HA_TRYING);          /* no picture came: not proven */
    now += HA_SETTLE_MS + 1; hmi_auto_settle(1); NEED(mark() == HA_RAN);
    NEED(hmi_auto_use(HG_SHOW) && mark() == HA_RAN);
    return 0;
}
static int again() { NEED(hmi_auto_try() && mark() == HA_TRYING); now += HA_SETTLE_MS + 1; hmi_auto_settle(0); NEED(mark() == HA_RAN); return 0; }
static int dies_later() { NEED(again() == 0); NEED(hmi_auto_use(HG_RELEASE) && mark() == HA_TRYING); return 0; }
static int no_mark() { NEED(!hmi_auto_try() && !g_iba_auto && !g_iba_profile); return 0; }
static int no_mark_later() { NEED(again() == 0); NEED(!chmod(".", 0555)); int u = hmi_auto_use(HG_RELEASE); chmod(".", 0755); NEED(!u && g_iba_auto); return 0; }
static int listed() { static IbaProfile p; g_iba_profile = &p; NEED(!hmi_auto_try() && g_iba_profile == &p); NEED(hmi_auto_use(HG_SHOW) && !mark()); hmi_auto_settle(1); NEED(!mark()); return 0; }
static int units() {
    unsigned V = r.addr[HA_UNIT_VPTR], X = r.addr[HA_EXEC_VPTR]; g_ha = r;
    void* U = (void*)(unsigned long)UNIT;
#define FOUND (ha_unit(4, 0x3c8) == U)
#define NONE (!ha_unit(4, 0x3c8))
    NEED(FOUND);
    unit(UNIT, V, 4, X); NEED(FOUND);                          /* the class itself */
    unit(UNIT, V, 3, X); NEED(NONE);                           /* another thread's */
    unit(UNIT, V, 4, X + 4); NEED(NONE);                       /* no executor in it */
    unit(UNIT, V + 4, 4, X); NEED(NONE);                       /* another class */
    unit(UNIT, 0xfffffff0, 4, X); NEED(NONE);
    unit(UNIT, APPV, 4, X); NEED(FOUND);
    w(APPTI + 20, 0x402); NEED(NONE); w(APPTI + 20, 2);        /* the base is not at the object's start */
    w(APPTI + 16, APPTI); NEED(NONE); w(APPTI + 8, TI); NEED(FOUND);   /* a class with one base */
    unit(UNIT + 0x1000, V, 4, X); NEED(NONE);                  /* two of them */
    unit(UNIT + 0x1000, V, 5, X); w(LIST, 0xfffffff0); NEED(NONE);
    w(LIST + 8, UNIT); NEED(FOUND);                            /* an address that is not mapped is passed over */
    w(r.addr[HA_UNITS], 0); NEED(NONE);
    return 0;
}
static int no_unit() { unit(UNIT, APPV, 9, r.addr[HA_EXEC_VPTR]); return refused_unmarked(); }
int main() {
    hmimain(); fresh();
    cic("the HMI thread's unit", units);
    cic("no unit: refused before the mark", no_unit);
    cic("listed build", listed);
    unlink(CPL_HMI_AUTO_ON); cic("no switch", refused_unmarked); fresh();
    unlink(CPL_HMI_AUTO_FILE); cic("no file", refused_unmarked); fresh();
    put(CPL_HMI_AUTO_FILE, &r, sizeof r - 1); cic("short file", refused_unmarked);
    r.addr[3] ^= 4; put(CPL_HMI_AUTO_FILE, &r, sizeof r); cic("damaged file", refused_unmarked); hmimain(); fresh();
    hmi[0x300] ^= 1; cic("other symbols", refused_unmarked); hmi[0x300] ^= 1;
    for (int i = 0; i < HA_NCODE; ++i) { unsigned o = r.addr[i] - 0x08040000 + 31; hmi[o] ^= 1; cic("other code", refused_unmarked); hmi[o] ^= 1; }
    hmi[52 + 16] ^= 8; cic("other size", refused_unmarked); hmi[52 + 16] ^= 8;
    r.addr[HA_BUILD] = 0x0805fff0; seal(); fresh(); cic("address at the end", refused_unmarked); hmimain(); fresh();
    r.addr[HA_APPMGR] = 0x08050000; seal(); fresh(); cic("data in code", refused_unmarked); hmimain(); fresh();
    /* wrong addresses once: no second try, at any later start */
    cic("first try dies", tries_and_dies);
    cic("second try", blocked); cic("third try", blocked);
    fresh(); cic("works", works); cic("next start", again);
    core[2] = 77; cic("crash dump since", blocked); core[2] = 0; cic("same dump", again);
    cic("dies at a later step", dies_later); cic("after that", blocked);
    fresh(); put(CPL_HMI_AUTO_MARK, "xx", 2); cic("torn mark", blocked);
    fresh(); put(CPL_HMI_AUTO_MARK, "", 0); cic("empty mark", blocked);
    fresh(); put(CPL_HMI_AUTO_MARK_NEW, "", 0); cic("mark cut short", blocked);
    if (getuid()) {
        fresh(); chmod(".", 0555); cic("no mark possible", no_mark); chmod(".", 0755);
        fresh(); cic("no mark possible later", no_mark_later);
    }
    puts("found addresses in CPPlugin: OK");
    return 0;
}
'''
SH = r'''
CDIR="$CAR/cpl"; CPAY="$USB/CPL"; V="$BIN/dspload"
inst() { cp "$1" "$2"; }
@FUNCS@
cpl_find_hmi || exit 1
cpl_keep_hmi || exit 1
'''


def one_install(d, funcs, on, hmi, fit, patch, had):
    car, usb, b, t = d / 'car', d / 'usb', d / 'bin', d / 't'
    for p in (car, usb / 'CPL', usb / 'CPLSET', b, t):
        p.mkdir(parents=True)
    old = {'findhmi.on': 'old', 'hmi_auto.bin': 'old', 'hmi_auto.run': 'old', 'libcicplay.so': 'old'}
    if had:
        (car / 'cpl').mkdir()
        for k, v in old.items():
            (car / 'cpl' / k).write_text(v)
    if on:
        (usb / 'CPLSET/findhmi.on').write_text('1\n')
    (usb / 'CPL/hmifind').write_text(f'#!/bin/sh\necho ran >>{d}/ran\n[ {hmi} != 3 ] || echo new >"$3"\nexit {hmi}\n')
    (b / 'dspload').write_text(f'#!/bin/sh\ncase $1 in fit) exit {fit};; patch) exit {patch};; esac\nexit 0\n')
    (b / 'dspload').chmod(0o755)
    r = subprocess.run(['sh', '-c', SH.replace('@FUNCS@', funcs.replace('/tmp/', f'{t}/'))],
                       env={'PATH': '/bin:/usr/bin', 'CAR': str(car), 'USB': str(usb), 'BIN': str(b)}, capture_output=True, text=True)
    got = {p.name: p.read_text().strip() for p in (car / 'cpl').iterdir()} if (car / 'cpl').exists() else None
    left = {k: v for k, v in old.items() if k not in ('findhmi.on', 'hmi_auto.bin')} if had else None
    case = (on, hmi, fit, patch, had, r.stdout, r.stderr, got)
    assert (d / 'ran').exists() == bool(on), case
    if not on or hmi == 0:
        assert r.returncode == 0 and got == left, case
    elif hmi == 3 and fit == 0 and patch in (0, 6):
        assert r.returncode == 0 and got == {**(left or {}), 'findhmi.on': '1', 'hmi_auto.bin': 'new'}, case
    else:
        assert r.returncode == 1 and got == (old if had else None), case     # nothing installed, nothing changed
    assert not list(t.iterdir()), case


def installer(tmp):
    src = (ROOT / 'installer/cpl_install.sh').read_text()
    order = src[src.index('cpl_install() {'):]
    assert order.index('cpl_find_hmi || return 1') < min(order.index(x) for x in ('cpl_logs', 'mkdir', 'cpl_dsp ||', 'inst "'))
    funcs = src[src.index('cpl_find_hmi() {'):src.index('# OEM exit icons (optional, from')]
    cases = list(itertools.product((0, 1), (0, 1, 2, 3), (0, 1, 5, 6), (0, 1, 6), (0, 1)))
    with ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:      # each case has its own directory
        list(pool.map(lambda c: one_install(tmp / f'i{c[0]}', funcs, *c[1]), enumerate(cases)))
    assert not (ROOT / 'stick/CPLSET/findhmi.on').exists(), 'the switch is off on the stick'
    print(f'installer: {len(cases)} cases OK')


def rules():
    """What the code says where it cannot be run here: Auto-open, the early capture, the hooks."""
    hmi, shim = ((ROOT / 'src/plugin' / f).read_text() for f in ('cpl_hmi.cpp', 'CPPlugin.cpp'))
    assert 'if (g_iba_auto) pu = g_ha_pu;' in hmi
    assert hmi.count('hmi_auto_try()') == 1 and 'if (g_iba_no_profile && !automatic && !g_sw_connecting) hmi_auto_try();' in hmi
    assert re.search(r'static int ao_eval\(\) \{\n[^\n]*\|\| g_iba_auto\) return AO_NOHMI;', hmi)
    assert re.search(r'static void ao_trigger\(\) \{\n\s*if \(g_iba_auto\) return;', hmi)
    assert re.search(r'static void keys_install\(\) \{\n\s*if \(g_iba_auto\)', hmi)
    assert 'hmi_auto' not in shim and 'g_ha' not in shim
    bind = hmi[hmi.index('cicplay_hmi_bind(const cpl_hmi_host* host) {'):]
    assert 'hmi_auto' not in bind[:bind.index('return &kHmiOps;')]
    ref = (ROOT / 'src/plugin/hmi_auto.h').read_text()
    for a in set(re.findall(r'iba_a\((0x0[0-9a-f]+)UL\)', hmi)):
        assert a in ref, f'{a}: the plugin uses it, hmifind does not look for it'
    print('rules in the source: OK')


def main():
    with tempfile.TemporaryDirectory() as t:
        tmp = Path(t)
        (tmp / 'a.cpp').write_text(CPP)
        subprocess.run([os.environ.get('CXX', 'c++'), '-std=gnu++11', '-O1', '-Wall', '-Wno-unused-function', '-Wno-unused-const-variable', '-Wno-unused-variable',
                        '-fsanitize=address,undefined', '-fno-sanitize-recover=all', f'-I{ROOT}/src/plugin', str(tmp / 'a.cpp'), '-o', str(tmp / 'a')], check=True)
        (tmp / 'hdd').mkdir()
        subprocess.run([tmp / 'a'], cwd=tmp / 'hdd', check=True)
        installer(tmp)
    rules()


if __name__ == '__main__':
    main()
