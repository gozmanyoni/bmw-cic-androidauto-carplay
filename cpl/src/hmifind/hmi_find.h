/* Finds what CPPlugin needs in an HmiMain that iba_profiles.h does not list. It only reads the image: nothing found is
 * called here.
 *
 * Every address needs two signs of different kinds, and they must agree:
 *   - the code: the 32 bytes of the reference build (iba_firmware.h, iba_marshal.h), without the words that move;
 *   - what names it: HmiMain keeps its dynamic symbols and relocations, so a function's use of a class, of a source
 *     file's name or of a vtable slot can be read by name, and so can the callers' constants (the member offsets).
 * The distances between functions of one source file, the same in every listed build of the usual layout, tell that
 * the functions between have kept their length. The object layout must be the usual one (kIbaLayoutStd): it is read from
 * BMW's destructors and the connection table's parser. Anything missing, double or different: refused.
 *
 * What this cannot see: a function that begins, is used and is as long as before but does something else. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../plugin/hmi_auto.h"
#include "../plugin/tui_key_scan.h"

typedef struct IbaAnchor IbaAnchor;
typedef struct IbaMarshalSig IbaMarshalSig;
typedef struct IbaXlat IbaXlat;
typedef struct IbaSigFix IbaSigFix;
typedef struct IbaLayout IbaLayout;
typedef struct IbaProfile IbaProfile;
#include "../plugin/iba_firmware.h"
#include "../plugin/iba_marshal.h"
#include "../plugin/iba_profiles.h"

typedef unsigned int u32;

struct hf {
    const unsigned char *d; u32 n;                /* the file */
    u32 tva, toff, tlen, dva, doff, dlen, dmem;   /* text and data segments */
    u32 sym, str, strsz, nsym, rela, nrela, got;
    int live;                                     /* the image is a running HmiMain's: its objects are built */
    char why[200];
};

static int hf_no(struct hf *f, const char *fmt, ...)
{
    va_list a;
    va_start(a, fmt); vsnprintf(f->why, sizeof f->why, fmt, a); va_end(a);
    return 1;
}
#define NO(...) return hf_no(f, __VA_ARGS__)

/* ------------------------------------------------------------------ the file */
static u32 rd32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
/* len bytes at an address, or 0 */
static const unsigned char *hf_at(const struct hf *f, u32 va, u32 len)
{
    if (va >= f->tva && va - f->tva < f->tlen && len <= f->tlen - (va - f->tva)) return f->d + f->toff + (va - f->tva);
    if (va >= f->dva && va - f->dva < f->dlen && len <= f->dlen - (va - f->dva)) return f->d + f->doff + (va - f->dva);
    return 0;
}
static int in_text(const struct hf *f, u32 va) { return va >= f->tva && va - f->tva < f->tlen; }
static int in_data(const struct hf *f, u32 va) { return va >= f->dva && va - f->dva < f->dmem; }
static u32 w32(const struct hf *f, u32 va) { const unsigned char *p = va & 3 ? 0 : hf_at(f, va, 4); return p ? rd32(p) : 0; }
/* an instruction; 0 (no instruction of SH4) outside the text */
static unsigned op(const struct hf *f, u32 va) { const unsigned char *p = in_text(f, va) ? hf_at(f, va, 2) : 0; return p ? p[0] | p[1] << 8 : 0; }
static int str_is(const struct hf *f, u32 va, const char *s)
{
    u32 n = strlen(s) + 1; const unsigned char *p = hf_at(f, va, n);
    return p && !memcmp(p, s, n);
}
static int str_ends(const struct hf *f, u32 va, const char *s)
{
    u32 i, n = strlen(s);
    for (i = 0; i < 160; i++) {
        const unsigned char *p = hf_at(f, va + i, 1);
        if (!p) return 0;
        if (!*p) return i >= n && str_is(f, va + i - n, s);
    }
    return 0;
}

static int hf_open(struct hf *f, const unsigned char *d, u32 n)
{
    u32 ph, pn, i, dyn = 0, dynsz = 0, hash = 0, relasz = 0;
    memset(f, 0, sizeof *f); f->d = d; f->n = n;
    if (n < 0x1000 || memcmp(d, "\177ELF\1\1", 6) || d[16] != 2 || d[18] != 42 || d[42] != 32) NO("not an SH ELF program");
    ph = rd32(d + 28); pn = d[44] | d[45] << 8;
    if (ph > 0x1000 - 32 || pn > 16 || ph + 32 * pn > 0x1000) NO("ELF headers not as expected");
    for (i = 0; i < pn; i++) {
        const unsigned char *p = d + ph + 32 * i; u32 t = rd32(p), o = rd32(p + 4), va = rd32(p + 8), fs = rd32(p + 16), ms = rd32(p + 20);
        if (t != 1 && t != 2) continue;
        if (o > n || fs > n - o) NO("HmiMain is cut off");
        if (va < 0x08000000u || va >= 0x0a000000u || ms > 0x02000000u || fs > ms) NO("segment address not as expected");
        if (t == 2) { dyn = va; dynsz = fs; }
        else if (rd32(p + 24) & 1) { if (f->tlen) NO("two code segments"); f->tva = va; f->toff = o; f->tlen = fs; }
        else { if (f->dlen) NO("two data segments"); f->dva = va; f->doff = o; f->dlen = fs; f->dmem = ms; }
    }
    if (!f->tlen || !f->dlen || !dyn || f->tva & 3 || f->toff & 3) NO("segments missing");
    for (i = 0; i + 8 <= dynsz; i += 8) {
        u32 t = w32(f, dyn + i), v = w32(f, dyn + i + 4);
        if (!t) break;
        if (t == 3) f->got = v; else if (t == 4) hash = v; else if (t == 5) f->str = v; else if (t == 6) f->sym = v;
        else if (t == 7) f->rela = v; else if (t == 8) relasz = v; else if (t == 10) f->strsz = v;
    }
    f->nsym = hash ? w32(f, hash + 4) : 0; f->nrela = relasz / 12;
    if (f->nsym < 1000 || f->nsym > 200000 || !f->strsz || !hf_at(f, f->sym, 16 * f->nsym) || !hf_at(f, f->str, f->strsz) ||
        *hf_at(f, f->str + f->strsz - 1, 1) || !f->nrela || f->nrela > 400000 || !hf_at(f, f->rela, 12 * f->nrela) || !in_data(f, f->got))
        NO("no symbol table as expected");
    return 0;
}

/* a defined symbol's address, 0: none, or two with different addresses */
static u32 sym(const struct hf *f, const char *name)
{
    const unsigned char *s = hf_at(f, f->sym, 16 * f->nsym), *t = hf_at(f, f->str, f->strsz); u32 i, r = 0;
    for (i = 0; i < f->nsym; i++, s += 16) {
        u32 o = rd32(s), v = rd32(s + 4);
        if (o >= f->strsz || !v || !(s[14] | s[15]) || strcmp((const char *)t + o, name)) continue;
        if (r && r != v) return 0;
        r = v;
    }
    return r;
}
/* the name of what a GOT slot is filled with at the start, or "" */
static const char *got_name(const struct hf *f, u32 slot)
{
    const unsigned char *r = hf_at(f, f->rela, 12 * f->nrela); u32 i;
    if (slot & 3 || !in_data(f, slot)) return "";
    for (i = 0; i < f->nrela; i++, r += 12)
        if (rd32(r) == slot) {
            u32 s = rd32(r + 4) >> 8, o;
            if (s >= f->nsym) return "";
            o = rd32(hf_at(f, f->sym + 16 * s, 16));
            return o < f->strsz ? (const char *)hf_at(f, f->str + o, 1) : "";
        }
    return "";
}
/* the class a vtable belongs to: its symbol's address, checked by its type's name; 0 = no */
static u32 vtable(const struct hf *f, const char *mangled)
{
    char b[96]; u32 v;
    snprintf(b, sizeof b, "_ZTV%s", mangled);
    v = sym(f, b);
    if (!v || v & 3 || !in_data(f, v) || w32(f, v) || !str_is(f, w32(f, w32(f, v + 4) + 4), mangled)) return 0;
    return v + 8;
}

/* ------------------------------------------------------------------ a function */
#define FN_MAX 700
enum { L_WORD, L_CALL };
struct ref { u32 at, v; int kind; unsigned reg; };
struct fn { u32 a, end; int n, ncall; struct ref r[160]; };

/* the constants a function loads and the calls it makes, to its last rts; 1 = not read as a function */
static int fn_read(const struct hf *f, u32 a, struct fn *o)
{
    u32 reg[16], pool = 0xffffffffu, last = 0, pc; unsigned has = 0;
    o->a = a; o->n = o->ncall = 0; o->end = 0;
    if (a & 1 || !in_text(f, a)) return 1;
    for (pc = a; pc < a + 2 * FN_MAX && pc < pool; pc += 2) {
        unsigned x = op(f, pc), n = x >> 8 & 15; u32 t = 0; int call = 0;
        if (last && pc > last && pc >= o->end) break;
        if (x >> 12 == 0xd) {
            u32 p = (pc & ~3u) + 4 + (x & 255) * 4;
            if (!in_text(f, p)) return 1;
            if (p < pool) pool = p;
            reg[n] = w32(f, p); has |= 1u << n;
            if (o->n == 160) return 1;
            o->r[o->n].at = pc; o->r[o->n].v = reg[n]; o->r[o->n].reg = n; o->r[o->n++].kind = L_WORD;
            continue;
        }
        if ((x & 0xf0ff) == 0x0003) { call = 1; if (has >> n & 1) t = pc + 4 + reg[n]; }
        else if ((x & 0xf0ff) == 0x400b) { call = 1; if (has >> n & 1) t = reg[n]; }
        else if (x >> 12 == 0xb) { int k = x & 0xfff; k -= (k & 0x800) << 1; call = 1; t = pc + 4 + 2 * k; }
        else if (x >> 12 == 0xa) { int k = x & 0xfff; k -= (k & 0x800) << 1; if (pc + 4 + 2 * k > o->end) o->end = pc + 4 + 2 * k; }
        else if (x >> 8 == 0x89 || x >> 8 == 0x8b || x >> 8 == 0x8d || x >> 8 == 0x8f) {
            int k = x & 255; k -= (k & 128) << 1; if (pc + 4 + 2 * k > o->end) o->end = pc + 4 + 2 * k;
        } else if (x == 0x000b) { last = pc + 2; continue; }
        else if ((x & 0xf00f) == 0x6003) { unsigned m = x >> 4 & 15; if (has >> m & 1) { reg[n] = reg[m]; has |= 1u << n; } else has &= ~(1u << n); }
        else if (x >> 12 == 6 || x >> 12 == 5 || x >> 12 == 9 || x >> 12 == 0xe || x >> 12 == 7) has &= ~(1u << n);
        if (!call) continue;
        if (o->n == 160) return 1;
        o->r[o->n].at = pc; o->r[o->n].v = in_text(f, t) && !(t & 1) ? t : 0; o->r[o->n].reg = n; o->r[o->n++].kind = L_CALL; o->ncall++;
    }
    if (!last) return 1;
    o->end = last + 2;
    return 0;
}
static u32 fn_call(const struct fn *o, int k)
{
    int i;
    for (i = 0; i < o->n; i++) if (o->r[i].kind == L_CALL && !k--) return o->r[i].v;
    return 0;
}
static int fn_calls(const struct fn *o, u32 t)
{
    int i, c = 0;
    for (i = 0; i < o->n; i++) c += o->r[i].kind == L_CALL && o->r[i].v == t;
    return t ? c : 0;
}
static int fn_uses(const struct hf *f, const struct fn *o, const char *name)
{
    int i;
    for (i = 0; i < o->n; i++) if (o->r[i].kind == L_WORD && o->r[i].v < 0x20000 && !strcmp(got_name(f, f->got + o->r[i].v), name)) return 1;
    return 0;
}
static int fn_string(const struct hf *f, const struct fn *o, const char *end)
{
    int i;
    for (i = 0; i < o->n; i++) if (o->r[i].kind == L_WORD && o->r[i].v >> 24 == 0xff && in_text(f, f->got + o->r[i].v) && str_ends(f, f->got + o->r[i].v, end)) return 1;
    return 0;
}
/* the constant a call adds to its first argument (r4), 0 = none: mov.w lit,Rx / add Rx,r4 (also in the delay slot) */
static unsigned call_offset(const struct hf *f, u32 call)
{
    int k, j; unsigned x, m;
    for (k = 0; k < 8; k++) {
        u32 at = k ? call - 2 * k : call + 2;
        x = op(f, at);
        if (k > 1 && ((x & 0xf0ff) == 0x0003 || (x & 0xf0ff) == 0x400b)) return 0;
        if ((x & 0xff0f) == 0x6403) return 0;               /* r4 set later than the add */
        if ((x & 0xff0f) != 0x340c) continue;
        m = x >> 4 & 15;
        for (j = 1; j < 10; j++) {
            unsigned y = op(f, at - 2 * j); u32 p = at - 2 * j + 4 + (y & 255) * 2;
            if (y >> 12 == 9 && (y >> 8 & 15) == m) return op(f, p) < 0x8000 ? op(f, p) : 0;
            if ((y >> 12 == 6 || y >> 12 == 5 || y >> 12 == 0xe || y >> 12 == 0xd) && (y >> 8 & 15) == m) return 0;
        }
        return 0;
    }
    return 0;
}
/* the target of a member's call with r4 = this + off in a function, 0 = none or more than one */
static u32 member_call(const struct hf *f, const struct fn *o, unsigned off)
{
    int i; u32 t = 0;
    for (i = 0; i < o->n; i++) if (o->r[i].kind == L_CALL && call_offset(f, o->r[i].at) == off) { if (t) return 0; t = o->r[i].v; }
    return t;
}

/* ------------------------------------------------------------------ the whole text once */
#define HITS 4096
struct hits { u32 a[HITS]; int n; };
static struct hits g_hit[HA_NCODE];
/* the role function has a second known form (iba_profiles.h: B1009, B1103) */
static const unsigned char kRole2[32] = {0x86,0x2f,0xc6,0x2f,0xe6,0x2f,0x22,0x4f,0x17,0xc7,0x17,0xdc,0x0c,0x3c,0x17,0xd1,0x03,0x01,0xf3,0x6e,0x08,0x20,0x0c,0x8f,0x03,0x68,0x15,0xd1,0xc3,0x64,0x1c,0x34};
static const unsigned char *g_sig[HA_NCODE];
static int sig_len(int i) { return i == HA_CTOR ? 24 : i == HA_STREAM_DTOR ? 20 : 32; }   /* then words that move */

static int sig_load(struct hf *f)
{
    unsigned i, j;
    for (i = 0; i < HA_NCODE; i++) {
        g_sig[i] = 0; g_hit[i].n = 0;
        for (j = 0; j < IBA_N(kIbaAnchors); j++) if (kIbaAnchors[j].address == kHmiAutoRef[i]) g_sig[i] = kIbaAnchors[j].bytes;
        for (j = 0; j < IBA_N(kIbaMarshalSigs); j++) if (kIbaMarshalSigs[j].address == kHmiAutoRef[i]) g_sig[i] = kIbaMarshalSigs[j].bytes;
        if (!g_sig[i]) NO("no signature %u", i);
    }
    if (IBA_N(kIbaAnchors) + IBA_N(kIbaMarshalSigs) != HA_NCODE) NO("signatures and hmi_auto.h differ");
    return 0;
}
static int hit(const struct hits *h, u32 a) { int i; for (i = 0; i < h->n; i++) if (h->a[i] == a) return 1; return 0; }

/* who calls the copies of the functions that have many: the offsets used, one bit each */
static const unsigned kOffs[] = {0x6c8, 0x760, 0x890, 0x754, 0x6f4, 0x7ec, 0x78c};
enum { O_BUILD = 1, O_REMOVE = 2, O_TABLE = 4, O_BUILD_OK = 8, O_BUILD_ERR = 16, O_REMOVE_OK = 32, O_REMOVE_ERR = 64 };
static unsigned char g_off[HA_NCODE][HITS];

static int find_hit(const struct hits *h, u32 a)
{
    int lo = 0, hi = h->n - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (h->a[m] == a) return m; if (h->a[m] < a) lo = m + 1; else hi = m - 1; }
    return -1;
}
static int scan(struct hf *f)
{
    static const int kMany[] = {HA_ADDL, HA_ADDP, HA_BUILD};
    const unsigned char *t = f->d + f->toff; u32 o; unsigned i, k; int j;
    for (o = 0; o + 32 <= f->tlen; o += 4) {
        const unsigned char *p = t + o;
        if (p[1] != 0x2f) continue;                         /* every one of them begins with a push */
        for (i = 0; i < HA_NCODE; i++) {
            const unsigned char *s = g_sig[i];
            if (memcmp(p, s, sig_len(i)) && (i != HA_ROLE || memcmp(p, kRole2, 32))) continue;
            if (g_hit[i].n == HITS) NO("function %u: too many places", i);
            g_hit[i].a[g_hit[i].n++] = f->tva + o;
        }
    }
    memset(g_off, 0, sizeof g_off);
    for (o = 24; o + 4 <= f->tlen; o += 2) {                /* the calls */
        const unsigned char *p = t + o; unsigned r, off; u32 at = f->tva + o, dest = 0;
        if (p[0] != 0x03 || p[1] & 0xf0) continue;
        r = p[1] & 15;
        for (k = 1; k < 10; k++) {
            unsigned x = op(f, at - 2 * k);
            if (x >> 8 == (0xd0 | r)) { dest = at + 4 + w32(f, ((at - 2 * k) & ~3u) + 4 + (x & 255) * 4); break; }
        }
        if (!dest) continue;
        for (i = 0; i < 3; i++) {
            if ((j = find_hit(&g_hit[kMany[i]], dest)) < 0) continue;
            off = call_offset(f, at);
            for (k = 0; k < IBA_N(kOffs); k++) if (off == kOffs[k]) g_off[kMany[i]][j] |= 1u << k;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ the search */
static int shape(const struct hf *f, u32 a, const unsigned short *w, int n)
{
    int i;
    for (i = 0; i < n; i++) if (op(f, a + 2 * i) != w[i]) return 0;
    return 1;
}
/* return *(this + 4 * d), as gcc 3.3 writes it */
static int is_getter(const struct hf *f, u32 a, unsigned d)
{
    unsigned short w[8] = {0x2fe6, 0x4f22, 0x6ef3, 0x5040, 0x6fe3, 0x4f26, 0x000b, 0x6ef6};
    w[3] |= d;
    return shape(f, a, w, 8);
}
static int one(struct hf *f, u32 *v, int i, const char *what)
{
    if (g_hit[i].n != 1) NO("%s: %d places", what, g_hit[i].n);
    v[i] = g_hit[i].a[0];
    return 0;
}
/* a function that a vtable slot names must also have the code */
static int slot(struct hf *f, u32 *v, int i, u32 vt, int n, const char *what)
{
    u32 a = w32(f, vt + 4 * n);
    if (!in_text(f, a) || !hit(&g_hit[i], a)) NO("%s: vtable slot %d has other code", what, n);
    v[i] = a;
    return 0;
}

static struct fn g_a, g_b, g_c;

static int hf_find(struct hf *f, u32 *v)
{
    static const struct { int a, b; int d, d2; } kDist[] = {   /* the same in the 20 listed builds of the usual layout */
        {HA_LMGET, HA_LAYER_GA, 0x56c, 0}, {HA_LAYER_GA, HA_LAYER_SA, 0x5c, 0}, {HA_SETALPHA, HA_GETALPHA, 0x68, 0},
        {HA_FACTORY, HA_BUILD, 0x158, 0}, {HA_BUILD, HA_REMOVE, 0x158, 0},
        {HA_VALID, HA_OPEN, 0x504, 0}, {HA_OPEN, HA_SEND, 0xe8, 0}, {HA_PUT, HA_STREAM, 0x954, 0},
        {HA_EXEC_ADD, HA_EXEC_LOOP, 0x340, 0x348}, {HA_ROLE, HA_TARGET_DTOR, 0x1b0, 0x1c0},
        {HA_LMGET, HA_COMMIT, 0xc50, 0}, {HA_COMMIT, HA_DRAW_BEGIN, 0x21b4, 0}, {HA_COMMIT, HA_DRAW_END, -0xec8, 0}};
    static const unsigned short kCommit[4] = {0x2fe6, 0x4f22, 0x5041, 0x8801};
    u32 vt_target, vt_cm, vt_build, vt_remove, vt_table, vt_exec, vt_draw, vt_mgr, vt_layer, vt_app, dt, a, b, t, k, pool;
    int i, j, n, c1, c2; unsigned long gi;

    memset(v, 0, HA_N * sizeof *v);
    if (sig_load(f) || scan(f)) return 1;
#define VT(var, name) if (!(var = vtable(f, name))) NO("class %s not found", name)
    VT(vt_target, "15CDelegateTarget"); VT(vt_cm, "20CPxyConnectionMaster"); VT(vt_exec, "16CHmiExecutorTask");
    VT(vt_build, "N20CPxyConnectionMaster24CBuildHighSyncConnectionE");
    VT(vt_remove, "N20CPxyConnectionMaster25CRemoveHighSyncConnectionE");
    VT(vt_table, "N20CPxyConnectionMaster27CHighSyncConnectionTableExtE");
    VT(vt_draw, "12COSQNXGFDraw"); VT(vt_mgr, "16COSQNXGFLayerMgr"); VT(vt_layer, "13COSQNXGFLayer");
    VT(vt_app, "22CHmiApplicationManager");
#undef VT

    /* the listener target: its constructor holds its vtable's address, whose slot 0 is the destructor */
    if (one(f, v, HA_CTOR, "listener target")) return 1;
    if (w32(f, v[HA_CTOR] + 24) != vt_target || !in_text(f, w32(f, v[HA_CTOR] + 28))) NO("listener target: another class");
    if (slot(f, v, HA_TARGET_DTOR, vt_target, 0, "listener target")) return 1;

    /* the connection master */
    if (one(f, v, HA_FACTORY, "connection master")) return 1;
    if (fn_read(f, v[HA_FACTORY], &g_a) || !fn_uses(f, &g_a, "_ZTI20CPxyConnectionMaster") || !fn_uses(f, &g_a, "_ZTI8CSvcBase")) NO("connection master: another class");
    /* its members' offsets, by its destructor: which member's destructor it calls where */
    dt = w32(f, vt_cm);
    if (fn_read(f, dt, &g_a) || !fn_uses(f, &g_a, "_ZTV20CPxyConnectionMaster")) NO("connection master's destructor not read");
    if (member_call(f, &g_a, 0x6c8) != w32(f, vt_build) || !w32(f, vt_build)) NO("layout: the build member is not at 0x6c8");
    if (member_call(f, &g_a, 0x760) != w32(f, vt_remove) || !w32(f, vt_remove)) NO("layout: the remove member is not at 0x760");
    if (member_call(f, &g_a, 0x890) != w32(f, vt_table) || !w32(f, vt_table)) NO("layout: the connection table is not at 0x890");
    if (fn_read(f, w32(f, vt_build), &g_a) || !fn_uses(f, &g_a, "_ZTVN20CPxyConnectionMaster24CBuildHighSyncConnectionE") || !member_call(f, &g_a, 0x8c) ||
        fn_read(f, w32(f, vt_remove), &g_b) || !fn_uses(f, &g_b, "_ZTVN20CPxyConnectionMaster25CRemoveHighSyncConnectionE") ||
        member_call(f, &g_b, 0x8c) != member_call(f, &g_a, 0x8c)) NO("layout: the answers' listeners are not at +0x8c");
    v[HA_BUILD_VPTR] = vt_build;

    /* build and remove: one code, many places; in the class's own file (between its factory and
     * the table's destructor) told apart by the member HmiMain's own callers give them */
    for (i = 0; i < g_hit[HA_BUILD].n; i++) {
        unsigned m = g_off[HA_BUILD][i];
        if (g_hit[HA_BUILD].a[i] < v[HA_FACTORY] || g_hit[HA_BUILD].a[i] > w32(f, vt_table)) continue;   /* another class's file */
        if (m & O_BUILD) { if (m != O_BUILD || v[HA_BUILD]) NO("build: callers do not agree"); v[HA_BUILD] = g_hit[HA_BUILD].a[i]; }
        if (m & O_REMOVE) { if (m != O_REMOVE || v[HA_REMOVE]) NO("remove: callers do not agree"); v[HA_REMOVE] = g_hit[HA_BUILD].a[i]; }
    }
    if (!v[HA_BUILD] || !v[HA_REMOVE]) NO("build / remove: no caller found");

    /* the message functions: named by the two callers above, in the same order, and by their code */
    if (one(f, v, HA_STREAM, "stream") || one(f, v, HA_STREAM_DTOR, "stream's end") || one(f, v, HA_OPEN, "open") ||
        one(f, v, HA_SEND, "send") || one(f, v, HA_SVC_ERR, "service error") || one(f, v, HA_VALID, "valid")) return 1;
    for (i = 0; i < 2; i++) {
        if (fn_read(f, v[i ? HA_REMOVE : HA_BUILD], &g_a) || g_a.ncall != 9) NO("build / remove: other calls");
        t = fn_call(&g_a, 3);
        if (fn_call(&g_a, 0) != v[HA_STREAM] || fn_call(&g_a, 1) != v[HA_OPEN] || fn_call(&g_a, 2) != v[HA_STREAM_DTOR] ||
            fn_call(&g_a, 5) != t || fn_call(&g_a, 7) != v[HA_SEND] || fn_calls(&g_a, v[HA_STREAM_DTOR]) != 4) NO("build / remove: other calls");
        if (fn_read(f, t, &g_b) || g_b.ncall != 1 || !hit(&g_hit[HA_PUT], fn_call(&g_b, 0))) NO("put: other code");
        if (i && v[HA_PUT] != fn_call(&g_b, 0)) NO("put: build and remove differ");
        v[HA_PUT] = fn_call(&g_b, 0);
    }
    if (fn_read(f, v[HA_OPEN], &g_a) || !fn_string(f, &g_a, "CSvcFunctionProxy.cpp") || !fn_calls(&g_a, v[HA_SVC_ERR])) NO("open: another function");
    if (fn_read(f, v[HA_SEND], &g_a) || !fn_uses(f, &g_a, "__OTFHmiServices_CSvcFunctionProxy_sendMsg")) NO("send: another function");

    /* the connection table: its destructor frees the array at +132; the parser behind sets the count at +116 and steps
     * by 8; the code that reads an entry asks "valid" first */
    if (fn_read(f, w32(f, vt_table), &g_a) || !fn_uses(f, &g_a, "_ZTVN20CPxyConnectionMaster27CHighSyncConnectionTableExtE")) NO("connection table's destructor not read");
    for (a = g_a.a, n = 0; a < g_a.end; a += 2) n += op(f, a) == 0x717c && op(f, a + 2) == 0x5412 && op(f, a + 4) == 0x2448;
    if (n != 1) NO("layout: the connection table's array is not at 132");
    a = w32(f, vt_table + 4 * 6);
    if (fn_read(f, a, &g_a)) NO("connection table's parser not read");
    for (i = c1 = 0; i < g_a.n; i++) {
        if (g_a.r[i].kind != L_CALL || !g_a.r[i].v || fn_read(f, g_a.r[i].v, &g_b)) continue;
        for (b = g_b.a; b < g_b.end; b += 2) if (op(f, b) == 0x7174 && (op(f, b + 2) & 0xff0f) == 0x2100) { c1++; break; }
    }
    for (b = g_a.a, c2 = 0; b < g_a.end; b += 2) {          /* mov #3,rx; shld rx,ry; mov.l @(8,rz),rw */
        unsigned x = op(f, b), y = op(f, b + 2);
        if ((x & 0xf0ff) == 0xe003 && (y & 0xf00f) == 0x400d && (y >> 4 & 15) == (x >> 8 & 15) && (op(f, b + 4) & 0xf00f) == 0x5002) c2++;
    }
    if (c1 != 1 || c2 < 2) NO("layout: the connection table's count or entries are not as expected");
    for (a = w32(f, vt_table), b = w32(f, vt_table + 4 * 6), c1 = 0; a < b && b - a < 0x800; a += 2) {
        unsigned x = op(f, a);
        if ((x & 0xf0ff) != 0x0003) continue;
        for (k = 1; k < 6; k++) if (op(f, a - 2 * k) >> 8 == (0xd0 | (x >> 8 & 15))) break;
        if (k == 6) continue;
        t = a + 4 + w32(f, ((a - 2 * k) & ~3u) + 4 + (op(f, a - 2 * k) & 255) * 4);
        if (!fn_read(f, t, &g_b) && fn_call(&g_b, 0) == v[HA_VALID]) c1++;
    }
    if (!c1) NO("valid: not what the connection table asks");
    { static const unsigned short w[9] = {0x2fe6, 0x4f22, 0x6ef3, 0x7440, 0x5049, 0x6fe3, 0x4f26, 0x000b, 0x6ef6};
      if (!shape(f, v[HA_VALID], w, 9)) NO("layout: valid is not at +0x64"); }

    /* the listeners: one code per class, all calling the same function; copies HmiMain itself uses on these members */
    for (i = 0, t = 0; i < 2; i++) {
        int h = i ? HA_ADDP : HA_ADDL; unsigned all = 0; u32 same = 0;
        for (j = 0; j < g_hit[h].n; j++) {
            if (!g_off[h][j]) continue;
            all |= g_off[h][j];
            if (fn_read(f, g_hit[h].a[j], &g_a) || g_a.ncall != 1 || !(t = fn_call(&g_a, 0)) || (same && t != same)) NO("listener: the copies differ");
            same = t;
        }
        c1 = i ? O_TABLE : O_BUILD_OK | O_BUILD_ERR | O_REMOVE_OK | O_REMOVE_ERR;
        if ((all & c1) != c1 || (!i && all & O_TABLE))
            NO("layout: the listeners' members are not as expected (%x)", all);
    }
    for (j = 0; j < g_hit[HA_ADDL].n; j++) {
        a = g_hit[HA_ADDL].a[j];
        if ((g_off[HA_ADDL][j] & (O_BUILD_OK | O_REMOVE_OK)) != (O_BUILD_OK | O_REMOVE_OK)) continue;
        for (i = 0; i < g_hit[HA_ADDP].n; i++) if (g_hit[HA_ADDP].a[i] > a && g_hit[HA_ADDP].a[i] < a + 0x200 && g_off[HA_ADDP][i] & O_TABLE) break;
        if (i == g_hit[HA_ADDP].n) continue;
        v[HA_ADDL] = a; v[HA_ADDP] = g_hit[HA_ADDP].a[i];   /* the first class that uses all: they are the same */
        break;
    }
    if (!v[HA_ADDL]) NO("listener: no copy used for both answers");

    /* the executor */
    if (one(f, v, HA_EXEC_ADD, "executor") || one(f, v, HA_EXEC_LOOP, "executor's loop") || slot(f, v, HA_EXEC_LOOP, vt_exec, 5, "executor's loop")) return 1;
    if (fn_read(f, v[HA_EXEC_ADD], &g_a) || !fn_string(f, &g_a, "CHmiExecutorTask.cpp") || !fn_uses(f, &g_a, "__OTFHmiCom_CHmiExecutorTaskEvent_execute")) NO("executor: another function");
    v[HA_EXEC_VPTR] = vt_exec;
    if (one(f, v, HA_ROLE, "role")) return 1;
    if (fn_read(f, v[HA_ROLE], &g_a) || !fn_string(f, &g_a, "CRoleSubsystem.cpp")) NO("role: another function");
    for (i = 0; i < g_hit[HA_PROCUNIT].n; i++) {
        if (fn_read(f, g_hit[HA_PROCUNIT].a[i], &g_a) || !fn_uses(f, &g_a, "_ZTI12CHmiProcUnit")) continue;
        if (v[HA_PROCUNIT]) NO("ProcUnit: two places");
        v[HA_PROCUNIT] = g_a.a;
    }
    if (!v[HA_PROCUNIT]) NO("ProcUnit: not found");
    /* the list it looks its thread up in: ProcUnit's first call -> (pthread_self, look-up by a unit's word at +4) */
    if (!(v[HA_UNIT_VPTR] = vtable(f, "12CHmiProcUnit"))) NO("class 12CHmiProcUnit not found");
    if (fn_read(f, v[HA_PROCUNIT], &g_a) || fn_read(f, fn_call(&g_a, 0), &g_b) || g_b.ncall != 2 || fn_read(f, fn_call(&g_b, 1), &g_a)) NO("thread units: look-up not found");
    for (i = 0, a = b = 0; i < g_a.n; i++) {
        t = f->got + g_a.r[i].v;
        if (g_a.r[i].kind != L_WORD || g_a.r[i].v >> 24 == 0xff || !in_data(f, t) || t & 3 || *got_name(f, t) || t == a || t == b) continue;
        if (!a) a = t; else if (!b) b = t; else NO("thread units: three variables");
    }
    for (t = g_a.a, k = 0; t < g_a.end; t += 2) k += (op(f, t) & 0xf00f) == 0x5001 && (op(f, t + 2) & 0xf00f) == 0x3000;
    if (!a || k != 1 || (b && (a > b ? a - b : b - a) > 0x40)) NO("thread units: not read");
    v[HA_UNITS] = b && b < a ? b : a;

    /* the layers */
    if (slot(f, v, HA_LMGET, vt_draw, 20, "layer manager") || slot(f, v, HA_SETALPHA, vt_mgr, 14, "SetAlpha") ||
        slot(f, v, HA_GETALPHA, vt_mgr, 15, "GetAlpha") || slot(f, v, HA_LAYER_GA, vt_layer, 8, "layer alpha") ||
        slot(f, v, HA_LAYER_SA, vt_layer, 9, "layer alpha")) return 1;
    if (one(f, v, HA_LMGET, "layer manager") || one(f, v, HA_SETALPHA, "SetAlpha") || one(f, v, HA_GETALPHA, "GetAlpha")) return 1;
    if (!is_getter(f, w32(f, vt_layer + 4 * 17), 14)) NO("layout: a layer's number is not in slot 17");
    v[HA_COMMIT] = w32(f, vt_mgr + 4 * 18); v[HA_DRAW_BEGIN] = w32(f, vt_draw + 4 * 11); v[HA_DRAW_END] = w32(f, vt_draw + 4 * 9);
    if (!shape(f, v[HA_COMMIT], kCommit, 4)) NO("commit: other code");

    /* the helper that switches the video layer: found by its assert text, it holds the counter and gets the draw object */
    for (t = 0, n = 0, k = 0; k + 32 < f->tlen; k++)
        if (f->d[f->toff + k] == 's' && !memcmp(f->d + f->toff + k, "s_videoLayerEnablingCounter > 0", 32)) { t = f->tva + k; n++; }
    if (n != 1) NO("video layer counter: its text is there %d times", n);
    for (k = 0, n = 0, pool = 0; k + 4 <= f->tlen; k += 4) if (rd32(f->d + f->toff + k) == t - f->got) { pool = f->tva + k; n++; }
    if (n != 1) NO("video layer counter: %d users of its text", n);
    for (a = pool & ~3u, b = 0; a > pool - 0x300 && !b; a -= 2) {   /* up to the function's mova of its GOT word */
        unsigned x = op(f, a), y = op(f, a + 2);
        if (x >> 8 == 0xc7 && y >> 8 == 0xdc && op(f, a + 4) == 0x3c0c) b = a;
    }
    if (!b) NO("video layer counter: its function not found");
    while (op(f, b - 2) >> 8 == 0x2f || op(f, b - 2) == 0x4f22) b -= 2;
    if (fn_read(f, b, &g_a) || g_a.end < b + 0x80 || !fn_string(f, &g_a, "LayerToolkit.cpp")) NO("video layer counter: its function not read");
    for (i = 0, t = 0, n = 0; i < g_a.n; i++) {
        a = f->got + g_a.r[i].v;
        if (g_a.r[i].kind != L_WORD || !in_data(f, a) || a & 3 || *got_name(f, a)) continue;
        for (j = 0, c1 = 0; j < g_a.n; j++) if (g_a.r[j].kind == L_CALL && j && g_a.r[j].at > g_a.r[i].at && g_a.r[j].at <= g_a.r[i].at + 6 && g_a.r[j].reg == g_a.r[i].reg) c1 = 1;
        if (c1) continue;                                   /* a call's distance, not an address */
        if (t && t != a) NO("video layer counter: two variables");
        t = a; n++;
    }
    for (a = g_a.a, c1 = c2 = 0; a < g_a.end; a += 2) { c1 += (op(f, a) & 0xf0ff) == 0x7001; c2 += (op(f, a) & 0xf0ff) == 0x70ff; }
    if (n < 4 || c1 != 1 || c2 != 1 || w32(f, t) > (f->live ? 16u : 0u)) NO("video layer counter: not counted up and down (%d %d %d)", n, c1, c2);
    v[HA_COUNTER] = t;
    /* the draw object: many same functions over one variable; the one the helper calls */
    v[HA_DRAW] = fn_call(&g_a, 0);
    if (!hit(&g_hit[HA_DRAW], v[HA_DRAW]) || fn_read(f, v[HA_DRAW], &g_b) || !fn_uses(f, &g_b, "_ZN9CHmiMedia8m_pIDrawE")) NO("draw object: another function");

    /* the application manager: its getInstance by the main menu's code, the object by getInstance's */
    a = sym(f, "_ZN14CHmiMainMenuL615controllerEventEPK9CHmiEvent");
    if (!a || !hf_at(f, a, TUI_APPMGR_SCAN_BYTES) || tui_key_scan_appmgr(hf_at(f, a, TUI_APPMGR_SCAN_BYTES), TUI_APPMGR_SCAN_BYTES, a, &gi)) NO("application manager: getInstance not found");
    if (fn_read(f, (u32)gi, &g_a)) NO("application manager: getInstance not read");
    for (i = 0, t = 0; i < g_a.n; i++) {                    /* the variable loaded twice: built, then returned */
        for (j = 0, n = 0; j < g_a.n; j++) n += g_a.r[j].kind == L_WORD && g_a.r[j].v == g_a.r[i].v;
        a = f->got + g_a.r[i].v;
        if (g_a.r[i].kind != L_WORD || n != 2 || !in_data(f, a)) continue;
        if (t && t != a) NO("application manager: two objects");
        t = a;
    }
    b = fn_call(&g_a, 0);
    if (!t || t & 3 || (w32(f, t) && (!f->live || w32(f, t) != vt_app)) || fn_read(f, b, &g_b) || !fn_uses(f, &g_b, "_ZTV22CHmiApplicationManager")) NO("application manager: its object not found");
    if (op(f, g_a.end - 2) >> 8 != 0x68 || !is_getter(f, w32(f, vt_app + 4 * 6), 15)) NO("layout: the active application is not at +60");
    v[HA_APPMGR] = t; v[HA_APP_VPTR] = vt_app;

    for (i = 0; i < (int)IBA_N(kDist); i++) {
        int d = (int)(v[kDist[i].b] - v[kDist[i].a]);
        if (d != kDist[i].d && (!kDist[i].d2 || d != kDist[i].d2)) NO("distance %d is %#x: a function between has changed", i, d);
    }
    for (i = 0; i < HA_N; i++) {
        if (i < HA_NCODE ? !in_text(f, v[i]) || v[i] & 3 : i == HA_COMMIT || i == HA_DRAW_BEGIN || i == HA_DRAW_END ? !in_text(f, v[i]) || v[i] & 1 : !in_data(f, v[i]) || v[i] & 3) NO("address %d is out of place", i);
        for (j = 0; j < i; j++) if (v[i] == v[j]) NO("addresses %d and %d are the same", j, i);
    }
    return 0;
}

/* the built-in profile that fits, as iba_profile_select() does it, or 0 */
static const IbaProfile *hf_listed(const struct hf *f)
{
    unsigned p, i, k;
    for (p = 0; p < IBA_N(kIbaProfiles); p++) {
        const IbaProfile *pr = &kIbaProfiles[p]; int bad = 0;
        for (i = 0; !bad && i < IBA_N(kIbaAnchors) + IBA_N(kIbaMarshalSigs); i++) {
            int m = i >= IBA_N(kIbaAnchors);
            unsigned long from = m ? kIbaMarshalSigs[i - IBA_N(kIbaAnchors)].address : kIbaAnchors[i].address, to = from;
            const unsigned char *s = m ? kIbaMarshalSigs[i - IBA_N(kIbaAnchors)].bytes : kIbaAnchors[i].bytes, *c;
            for (k = 0; k < pr->nxlat; k++) if (pr->xlat[k].from == from) { to = pr->xlat[k].to; break; }
            for (k = 0; k < pr->nfix; k++) if (pr->fix[k].from == from) { s = pr->fix[k].bytes; break; }
            if (!to) continue;
            c = hf_at(f, (u32)to, 32);
            bad = !c || memcmp(c, s, 32);
        }
        if (!bad) return pr;
    }
    return 0;
}

/* the version text, "?" if there is none */
static void hf_name(const struct hf *f, char *o, unsigned n)
{
    u32 k; unsigned i;
    snprintf(o, n, "?");
    for (k = 0; k + 80 < f->tlen; k++) {
        const char *p = (const char *)f->d + f->toff + k;
        if (*p != 'C' || memcmp(p, "CIC_L", 5) || memcmp(p + 6, "_", 1)) continue;
        for (i = 7; i < 40 && p[i] != ' '; i++) if (p[i] < 33 || p[i] > 126) break;
        if (p[i] != ' ' || p[i + 1] != 'B') continue;
        for (p += i + 1, i = 0; i + 1 < n && i < 40 && p[i] >= 32 && p[i] < 127 && memcmp(p + i, " - ", 3); i++) o[i] = p[i];
        o[i] = 0;
        return;
    }
}

static void hf_result(const struct hf *f, const u32 *v, struct HmiAuto *o)
{
    int i;
    memset(o, 0, sizeof *o);
    o->magic = HMI_AUTO_MAGIC; o->version = HMI_AUTO_VERSION; o->size = sizeof *o;
    o->sym_addr = f->sym; o->sym_len = 16 * f->nsym; o->sym_fnv = hmi_auto_fnv(hf_at(f, f->sym, o->sym_len), o->sym_len);
    o->text_len = f->tlen; o->data_len = f->dlen;
    for (i = 0; i < HA_N; i++) o->addr[i] = v[i];
    for (i = 0; i < HA_NCODE; i++) memcpy(o->sig[i], hf_at(f, v[i], 32), 32);
    hf_name(f, o->name, sizeof o->name);
    o->fnv = hmi_auto_fnv(o, sizeof *o - sizeof o->fnv);
}
