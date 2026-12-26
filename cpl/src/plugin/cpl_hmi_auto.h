/* An HmiMain that iba_profiles.h does not list, with addresses the installer found in its file (src/hmifind, hmi_auto.h):
 * the rules for using them. Experimental, and off without CPL_HMI_AUTO_ON.
 *  - Nothing here runs before the user presses Connect: not at the CIC's start, not by Auto-open.
 *  - The file must be whole and belong to the HmiMain that runs: segment sizes, symbol table, every function's start.
 *  - CPL_HMI_AUTO_MARK says "trying" on the HDD (fsync) before found functions are called for the first time: at
 *    Connect, at the display's start, at the first request and release of an audio source, at the first camera view. It says "ran"
 *    HA_SETTLE_MS after that. "trying" at a later CIC start, a mark that cannot be read, or an HmiMain crash dump that
 *    was not there when the mark was written: blocked, until the mark is deleted. No mark written: nothing is called.
 * The mark's state is HMI-thread only but for g_ha_open and g_ha_ms, which the auto-open thread reads. */
#ifndef CPL_HMI_AUTO_H
#define CPL_HMI_AUTO_H
#include "hmi_auto.h"

#ifndef HA_PTR
#define HA_PTR(a) ((const unsigned char*)(unsigned long)(a))
#endif
#define HA_ELF 0x08040000u
enum { HA_SETTLE_MS = 10000, HA_TRYING = 0x54525931 /* "1YRT" */, HA_RAN = 0x4e415231 };
enum { HG_CONNECT = 1, HG_SHOW = 2, HG_RELEASE = 4, HG_CAMERA = 8, HG_REQUEST = 16 };

static void* g_ha_pu = 0;                     /* the HMI thread's unit (ha_unit) */
static int g_iba_auto = 0;                    /* the profile in use is a found one */
static HmiAuto g_ha;
static IbaXlat g_ha_xlat[HA_NXLAT];
static IbaSigFix g_ha_fix[HA_NCODE];
static IbaProfile g_ha_prof;
static char g_ha_name[80];
static volatile unsigned g_ha_open = 0;       /* called, mark still "trying" */
static unsigned g_ha_proven = 0;
static volatile long g_ha_ms = 0;

static int ha_no(const char* why) { char b[160]; unsigned n = put_str(b, 0, "[cpl.hmiauto.refused] "); n = put_str(b, n, why); b[n] = 0; clog(b); return 0; }

static int ha_mark_write(unsigned state) {
    unsigned m[4], r[4] = {0, 0, 0, 0};
    m[0] = state; auto_core_id(m + 1);
    int f = open(CPL_HMI_AUTO_MARK_NEW, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (f < 0) return 0;
    int ok = write(f, m, sizeof m) == (int)sizeof m && fsync(f) == 0;
    if (close(f) != 0) ok = 0;
    if (!ok || rename(CPL_HMI_AUTO_MARK_NEW, CPL_HMI_AUTO_MARK) != 0) return 0;
    sync();
    f = open(CPL_HMI_AUTO_MARK, 0 /* O_RDONLY */);
    if (f < 0) return 0;
    ok = read(f, r, sizeof r) == (int)sizeof r && fsync(f) == 0;
    close(f);
    for (int i = 0; i < 4; ++i) if (r[i] != m[i]) ok = 0;
    return ok;
}
/* 0: none, or the last use ended well; else why not */
static const char* ha_mark_blocks() {
    unsigned m[4], now[3]; char x;
    if (!file_exists(CPL_HMI_AUTO_MARK)) return file_exists(CPL_HMI_AUTO_MARK_NEW) ? "a mark was being written when the CIC stopped" : 0;
    int f = open(CPL_HMI_AUTO_MARK, 0);
    if (f < 0) return "the mark cannot be read";
    int whole = read(f, m, sizeof m) == (int)sizeof m && read(f, &x, 1) == 0;
    close(f);
    if (!whole || (m[0] != HA_TRYING && m[0] != HA_RAN)) return "the mark is damaged";
    if (m[0] == HA_TRYING) return "the last try did not end well";
    auto_core_id(now);
    if (now[0] != m[1] || now[1] != m[2] || now[2] != m[3]) return "HmiMain crashed since the last use";
    return 0;
}

/* Is this the HmiMain the file was made from? Reads only what its program headers say is mapped. */
static int ha_same_hmi() {
    const unsigned char* eh = HA_PTR(HA_ELF);
    static const unsigned char id[6] = {0x7f, 'E', 'L', 'F', 1, 1};
    unsigned i, j, tlo = 0, thi = 0, dlo = 0, dhi = 0, dmem = 0;
    for (i = 0; i < 6; ++i) if (eh[i] != id[i]) return ha_no("no ELF header");
    unsigned ph = tui_rd32(eh + 28), n = tui_rd16(eh + 44);
    if (tui_rd16(eh + 42) != 32 || ph > 4096 || ph + n * 32 > 4096) return ha_no("ELF headers");
    for (i = 0; i < n; ++i) {
        const unsigned char* p = eh + ph + 32 * i;
        if (tui_rd32(p) != 1) continue;
        unsigned va = tui_rd32(p + 8), len = tui_rd32(p + 16);
        if (tui_rd32(p + 24) & 1) { tlo = va; thi = va + len; }
        else { dlo = va; dhi = va + len; dmem = va + tui_rd32(p + 20); }
    }
    if (tlo != HA_ELF || thi - tlo != g_ha.text_len || dhi - dlo != g_ha.data_len) return ha_no("another HmiMain runs (size)");
    if (g_ha.sym_addr < tlo || g_ha.sym_addr >= thi || g_ha.sym_len > thi - g_ha.sym_addr ||
        hmi_auto_fnv(HA_PTR(g_ha.sym_addr), g_ha.sym_len) != g_ha.sym_fnv) return ha_no("another HmiMain runs (symbols)");
    for (i = 0; i < HA_N; ++i) {
        unsigned a = g_ha.addr[i];
        int code = i < HA_NCODE || i == HA_COMMIT || i == HA_DRAW_BEGIN || i == HA_DRAW_END;
        if (code ? a < tlo || a > thi - 32 : a < dlo || a > dmem - 64) return ha_no("an address outside HmiMain");
        for (j = 0; i < HA_NCODE && j < 32; ++j) if (HA_PTR(a)[j] != g_ha.sig[i][j]) return ha_no("another HmiMain runs (code)");
    }
    if (tui_rd32(HA_PTR(g_ha.addr[HA_EXEC_VPTR]) + 20) != g_ha.addr[HA_EXEC_LOOP]) return ha_no("another HmiMain runs (vtable)");
    return 1;
}

/* Before found functions of this group are called: 1 go on. A listed build: always 1. */
static int hmi_auto_use(unsigned group) {
    if (!g_iba_auto) return 1;
    if (g_ha_proven & group) return 1;
    g_ha_ms = mono_ms();
    if (g_ha_open & group) return 1;
    if (!g_ha_open && !ha_mark_write(HA_TRYING)) { ha_no("the mark cannot be written"); return 0; }
    g_ha_open |= group;
    clog_val("[cpl.hmiauto.trying] first use of found addresses, step", (int)group);
    return 1;
}
static int hmi_auto_due() { return g_ha_open && (unsigned long)(mono_ms() - g_ha_ms) > (unsigned long)HA_SETTLE_MS; }
/* HMI thread, from a job the executor ran: so HmiMain lives. picture: the display's steps count as proven only with it. */
static void hmi_auto_settle(int picture) {
    if (!hmi_auto_due()) return;
    if (!ha_mark_write(HA_RAN)) { g_ha_ms = mono_ms(); ha_no("the mark stays \"trying\""); return; }
    g_ha_proven |= picture ? g_ha_open : g_ha_open & ~(unsigned)HG_SHOW;
    g_ha_open = 0;
    clog("[cpl.hmiauto.ran] found addresses worked, mark updated");
}

/* The HMI thread's unit, which holds the executor. CurrentPU() gives a thread its own only, and Connect comes on another
 * thread; a listed build's was asked for at the CIC's start, which found functions may not be. So it is looked for in
 * HmiMain's own list, without a call: the one object whose class is CHmiProcUnit or has it as its first base (the HMI
 * thread's is a CHmiAppProcUnit), with the HMI thread's number and the found executor.
 * Reads go through /proc: an address that is not mapped is an error, not a crash. */
#ifndef HA_READ
static int ha_read(int fd, unsigned long a, void* out, unsigned n) {
    return lseek(fd, (long)a, 0) == (long)a && read(fd, out, n) == (int)n;
}
#define HA_READ ha_read
#endif
static int ha_is_unit(int fd, unsigned vptr) {
    unsigned want, ti, t[6];   /* the C++ type: {vtable, name, only base} or {vtable, name, flags, bases, first base, its offset << 8 | flags} */
    if (vptr & 3 || !HA_READ(fd, g_ha.addr[HA_UNIT_VPTR] - 4, &want, 4) || !HA_READ(fd, vptr - 4, &ti, 4) || !want) return 0;
    if (ti == want) return 1;
    return !(ti & 3) && HA_READ(fd, ti, t, sizeof t) && (t[2] == want || (t[3] >= 1 && t[3] < 8 && t[4] == want && t[5] >> 8 == 0));
}
static void* ha_unit(int tid, unsigned exec_off) {
    char path[32]; unsigned n = put_str(path, 0, "/proc/"); n = put_int(path, n, (int)getpid()); n = put_str(path, n, "/as"); path[n] = 0;
    unsigned var[8], w, x, found = 0; int many = 0;
    int fd = open(path, 0 /* O_RDONLY */);
    if (fd < 0) { ha_no("/proc/PID/as cannot be read"); return 0; }
    if (HA_READ(fd, g_ha.addr[HA_UNITS], var, sizeof var)) for (unsigned i = 0; i < 8; ++i) {
        if (!var[i] || var[i] & 3) continue;
        for (unsigned j = 0; j < 64; ++j) {
            unsigned u[2];
            if (!HA_READ(fd, var[i] + 4 * j, &w, 4)) break;
            if (!w || w & 3 || w == found || !HA_READ(fd, w, u, sizeof u)) continue;
            if (u[1] != (unsigned)tid || !ha_is_unit(fd, u[0])) continue;
            if (!HA_READ(fd, w + exec_off, &x, 4) || x != g_ha.addr[HA_EXEC_VPTR]) continue;
            if (found) many = 1;
            found = w;
        }
    }
    close(fd);
    if (!found || many) { ha_no(many ? "two units of the HMI thread" : "the HMI thread's unit not found"); return 0; }
    return (void*)(unsigned long)found;
}

/* Connect pressed on an HmiMain without a profile (HMI thread): 1 = g_iba_profile is the found one now. */
static int hmi_auto_try() {
    static int refused = 0;                   /* once per CIC start: a refusal does not change */
    const char* why;
    if (g_iba_auto) return 1;
    if (refused || g_iba_profile || !file_exists(CPL_HMI_AUTO_ON)) return 0;
    refused = 1;
    if ((why = ha_mark_blocks()) != 0) {
        clog("[cpl.hmiauto.blocked] found addresses are not used again (delete " CPL_HMI_AUTO_MARK " to allow it):"); clog(why);
        return 0;
    }
    int f = open(CPL_HMI_AUTO_FILE, 0);
    if (f < 0) return ha_no("no " CPL_HMI_AUTO_FILE " (the installer makes it)");
    char x; int whole = read(f, &g_ha, sizeof g_ha) == (int)sizeof g_ha && read(f, &x, 1) == 0;
    close(f);
    if (!whole || !hmi_auto_ok(&g_ha, sizeof g_ha)) return ha_no(CPL_HMI_AUTO_FILE " is damaged");
    if (!ha_same_hmi()) return 0;
    for (unsigned i = 0; i < HA_NXLAT; ++i) { g_ha_xlat[i].from = kHmiAutoRef[i]; g_ha_xlat[i].to = g_ha.addr[i]; }
    for (unsigned i = 0; i < HA_NCODE; ++i) {
        g_ha_fix[i].from = kHmiAutoRef[i];
        for (unsigned j = 0; j < 32; ++j) g_ha_fix[i].bytes[j] = g_ha.sig[i][j];
    }
    unsigned n = put_str(g_ha_name, 0, "found: "); n = put_str(g_ha_name, n, g_ha.name); g_ha_name[n] = 0;   /* no table names it */
    g_ha_prof.name = g_ha_name;
    g_ha_prof.xlat = g_ha_xlat; g_ha_prof.nxlat = HA_NXLAT; g_ha_prof.fix = g_ha_fix; g_ha_prof.nfix = HA_NCODE;
    g_ha_prof.pxy_delta = g_ha_prof.lm_slot_delta = 0; g_ha_prof.layout = 0;
    if (!(g_ha_pu = ha_unit(g_hmi_tid, 0x3c8))) return 0;   /* nothing was called yet: no mark needed */
    g_iba_auto = 1;
    if (!hmi_auto_use(HG_CONNECT)) { g_iba_auto = 0; return 0; }
    g_iba_profile = &g_ha_prof;
    clog("[cpl.hmiauto.on] experimental: CarPlay uses found addresses"); clog(g_ha_name);
    return 1;
}
#endif
