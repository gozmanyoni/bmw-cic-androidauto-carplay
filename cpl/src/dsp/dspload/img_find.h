/* Find BMW's addresses in a DSP image that has no kImg row. Included by dspload.c only.
 *
 * Patterns (img_find_tab.h, made from the 2363004 image) give each address from several places in the code. An address
 * counts when at least two patterns, or one pattern and a link, agree and none disagrees. Then the image's own structure
 * must fit: the decoder table's .cinit record holds exactly the functions found, the IPC has one call each of
 * pci_master_read and pci_master_write, the words to patch are the instructions expected, nothing refers to the memory
 * the blob takes, and the image uses the internal memory in the same places. Any doubt: the image is refused.
 * Messages number the addresses as in img_syms.h, then img_find_tab.h (F_).
 * Nothing here can tell whether BMW changed what a function does while its code still matches. */
#include "img_find_tab.h"

#define MAX_SEC 128
#define GAP_END 0x81ec0000u        /* the main code starts here in every known image */
#define N_OF(a) ((int)(sizeof(a) / sizeof(a)[0]))

struct sec { unsigned addr, size; long off; };
struct found { unsigned v[NFIND]; unsigned char votes[NFIND]; struct sec s[MAX_SEC]; int ns; };

/* the word at a DSP address, through the section that holds it (code sections: big ones in SDRAM); 0 = none */
static long va_off(const struct found *f, unsigned va)
{
    int i;
    for (i = 0; i < f->ns; i++)
        if (va >= f->s[i].addr && va - f->s[i].addr < (f->s[i].size & ~3u)) return f->s[i].off + (long)(va - f->s[i].addr);
    return 0;
}
static int is_code_sec(const struct sec *s) { return s->addr >= 0x80000000u && s->size >= 0x1000; }

static unsigned mvk_const(unsigned lo, unsigned hi) { return (hi >> 7 & 0xffffu) << 16 | (lo >> 7 & 0xffffu); }
static int is_b(unsigned w) { return (w & 0x7cu) == 0x10u; }
static unsigned b_target(unsigned va, unsigned w)
{
    int d = (int)(w << 4) >> 11;                 /* cst21 */
    return (va & ~31u) + ((unsigned)d << 2);
}

static unsigned pat_hash(const unsigned char *img, long o, int p)
{
    unsigned h = 2166136261u; int i, b;
    for (i = 0; i < kPat[p].n; i++) {
        unsigned w = be32(img + o + 4 * i), a = kPat[p].m1 >> i & 1, c = kPat[p].m2 >> i & 1;
        w &= a && c ? ~0x7fff00u : a ? ~0x7fff80u : c ? ~0x0fffff80u : ~0u;
        for (b = 24; b >= 0; b -= 8) h = (h ^ (w >> b & 0xff)) * 16777619u;
    }
    return h;
}

/* one pass over the code: every pattern's place, 0 none, -1 more than one */
static void pat_scan(const unsigned char *img, const struct found *f, long *at, unsigned *va)
{
    static short head[1024], next[N_OF(kPat)];
    int i, p;
#define PH(w) (((w) * 2654435761u) >> 22)
    for (i = 0; i < 1024; i++) head[i] = -1;
    for (p = 0; p < N_OF(kPat); p++) { at[p] = 0; next[p] = head[PH(kPat[p].word)]; head[PH(kPat[p].word)] = p; }
    for (i = 0; i < f->ns; i++) {
        const struct sec *s = &f->s[i]; long o, end = s->off + (long)(s->size & ~3u);
        if (!is_code_sec(s)) continue;
        for (o = s->off; o < end; o += 4) {
            unsigned w = be32(img + o);
            for (p = head[PH(w)]; p >= 0; p = next[p]) {
                long b = o - 4L * kPat[p].at;
                if (kPat[p].word != w || at[p] < 0 || b < s->off || b + 4L * kPat[p].n > end || pat_hash(img, b, p) != kPat[p].hash) continue;
                if (at[p]) at[p] = -1;
                else { at[p] = b; va[p] = s->addr + (unsigned)(b - s->off); }
            }
        }
    }
#undef PH
}

#define NO(...) do { printf("FIND refused: " __VA_ARGS__); printf("\n"); return 1; } while (0)

/* The addresses of the stock image img[0..n) in f->v. 0 = every one is sure. */
static int find_syms(const unsigned char *img, long n, struct found *f)
{
    static long at[N_OF(kPat)]; static unsigned va[N_OF(kPat)];
    long pos = 4; int i, p, bad = 0, used = 0;
    memset(f, 0, sizeof *f);
    if (walk(img, n)) NO("not a boot table");
    for (; be32(img + pos); pos += 8 + round4(be32(img + pos))) {
        if (f->ns == MAX_SEC) NO("more than %d sections", MAX_SEC);
        f->s[f->ns].size = be32(img + pos); f->s[f->ns].addr = be32(img + pos + 4); f->s[f->ns++].off = pos + 8;
    }
    pat_scan(img, f, at, va);
    for (p = 0; p < N_OF(kPat); p++) {
        unsigned v; int s = kPat[p].sym;
        if (at[p] <= 0) continue;
        used++;
        v = kPat[p].lo == 255 ? va[p] : mvk_const(be32(img + at[p] + 4 * kPat[p].lo), be32(img + at[p] + 4 * kPat[p].hi));
        v += kPat[p].off;
        if (f->votes[s] && f->v[s] != v) { printf("FIND address %d: 0x%08x or 0x%08x\n", s, f->v[s], v); bad++; }
        f->v[s] = v; f->votes[s]++;
    }
    printf("FIND %d of %d patterns found\n", used, N_OF(kPat));
    for (i = 0; i < f->ns; i++)
        if (f->s[i].addr == GAP_END) { f->v[S_IMG_MAIN_CODE_END] = GAP_END + f->s[i].size; f->votes[S_IMG_MAIN_CODE_END] = 2; }
    {   /* links: a wrong one is a contradiction, a right one confirms both ends */
        unsigned char ok[NFIND];
        memset(ok, 0, sizeof ok);
        for (i = 0; i < N_OF(kLink); i++) {
            int a = kLink[i].a, b = kLink[i].b;
            if (!f->votes[a] || !f->votes[b]) continue;
            if (f->v[a] != f->v[b] + (unsigned)kLink[i].d) { printf("FIND addresses %d and %d do not fit together\n", a, b); bad++; }
            else ok[a] = ok[b] = 1;
        }
        for (i = 0; i < NFIND; i++)
            if (f->votes[i] + ok[i] < 2) { printf("FIND address %d: %s\n", i, f->votes[i] ? "only one sign of it" : "not found"); bad++; }
    }
    if (bad) NO("%d doubts", bad);
    return 0;
}

/* the one place in the file where these words follow each other; 0 none, -1 more */
static long find_words(const unsigned char *img, long n, const unsigned *w, int nw)
{
    long o, r = 0; int i;
    for (o = 4; o + 4L * nw <= n; o += 4) {
        for (i = 0; i < nw && be32(img + o + 4 * i) == w[i]; i++) ;
        if (i == nw) { if (r) return -1; r = o; }
    }
    return r;
}

/* The kImg row and the symbols of the unknown stock image img[0..n). 0 = found. */
static int find_row(const unsigned char *img, long n, struct imgrow *r, unsigned *syms)
{
    static struct found f;
    static const unsigned kReady[] = { 0x020c0264u, 0x000c0362u, 0x00004000u, 0x0213ea58u, 0x02102dd8u };
    unsigned w[16], lo = 0, x; long o; int i, j, nlow = 0;
    if (find_syms(img, n, &f)) return 1;
    memset(r, 0, sizeof *r);
    sprintf(r->name, "auto-%ld", n);
    r->size = n; r->entry = be32(img); r->fnv = fnv1a(img, n);

    /* memory: the image's sections end below the blob's, and use the internal memory where 2363004 does */
    for (i = 0; i < f.ns; i++) {
        const struct sec *s = &f.s[i];
        if (s->addr < 0x80000000u) {
            for (j = 0; j < N_OF(kLow) && kLow[j] != s->addr; j++) ;
            if (j == N_OF(kLow)) NO("internal memory used at 0x%x", s->addr);
            nlow++;
        } else if (s->addr < GAP_END) {
            if (s->addr + s->size > GAP_END) NO("section 0x%08x reaches the main code", s->addr);
            if (s->addr + s->size > lo) lo = s->addr + s->size;
        }
    }
    if (nlow != N_OF(kLow)) NO("%d internal memory sections, not %d", nlow, N_OF(kLow));
    r->slot_lo = round4(lo); r->slot_hi = GAP_END;
    for (i = 0; i < NFIND; i++)
        if (f.v[i] % 4 || f.v[i] < 0x80000000u || f.v[i] >= 0x82000000u || (f.v[i] >= r->slot_lo && f.v[i] < GAP_END)) NO("address %d is 0x%08x", i, f.v[i]);
    for (i = 0; i < f.ns; i++) {                 /* no MVKL/MVKH pair makes an address in the gap */
        unsigned last[64]; long lat[64]; const struct sec *s = &f.s[i];
        if (!is_code_sec(s)) continue;
        for (j = 0; j < 64; j++) lat[j] = -1000;
        for (o = s->off; o < s->off + (long)(s->size & ~3u); o += 4) {
            x = be32(img + o); j = (int)(x >> 23 & 31) << 1 | (int)(x >> 1 & 1);
            if ((x & 0x7cu) == 0x28u) { last[j] = x; lat[j] = o; }
            else if ((x & 0x7cu) == 0x68u && o - lat[j] <= 96) {
                unsigned v = mvk_const(last[j], x);
                if (v >= r->slot_lo && v < GAP_END) NO("the image uses 0x%08x, inside the blob's memory", v);
            }
        }
    }

    /* the decoder's tables: .cinit records {size, address, words} */
    w[0] = 0x34; w[1] = f.v[S_SHIM_CAL_TABLE_ADDR]; w[2] = 0;
    for (i = 0; i < 12; i++) w[3 + i] = f.v[S_ORIG_CAL_ACTIVATE + i];
    if ((o = find_words(img, n, w, 15)) <= 0) NO("decoder table not where its functions say");
    for (i = 0; i < 12; i++) { r->t[i].off = o + 12 + 4 * i; r->t[i].old_w = w[3 + i]; }
    w[0] = 0x14; w[1] = f.v[S_SHIM_CAL_TABLE_ADDR] + 0x34; w[2] = 0;
    for (i = 0; i < 4; i++) w[3 + i] = f.v[S_ORIG_IDMA2_CHANGE + i];
    if ((o = find_words(img, n, w, 7)) <= 0) NO("IDMA2 table not where its functions say");
    for (i = 0; i < 4; i++) { r->t[12 + i].off = o + 12 + 4 * i; r->t[12 + i].old_w = w[3 + i]; }

    /* the only calls of pci_master_read and pci_master_write */
    for (i = 0; i < f.ns; i++) {
        const struct sec *s = &f.s[i];
        if (!is_code_sec(s)) continue;
        for (o = s->off; o < s->off + (long)(s->size & ~3u); o += 4) {
            unsigned a = s->addr + (unsigned)(o - s->off);
            x = be32(img + o);
            if (!is_b(x)) continue;
            for (j = 0; j < NHOOK; j++)
                if (b_target(a, x) == f.v[j ? S_IMG_PCI_MASTER_WRITE : S_IMG_PCI_MASTER_READ]) {
                    if (r->h[j].off) NO("more than one call of PCI function %d", j);
                    r->h[j].off = o; r->h[j].addr = a; r->h[j].old_w = x;
                }
        }
    }
    for (j = 0; j < NHOOK; j++)
        if (!r->h[j].off || !hook_word(r->h[j].addr, r->h[j].old_w, 0x81b00000u)) NO("no usable call of PCI function %d", j);

    /* the words to patch: the instruction must be the one the patch is for */
    for (i = 0; i < 3; i++)
        if (!(r->p[i].off = va_off(&f, f.v[F_SITE_WIDTH + i]))) NO("patch site %d outside the code", i);
    x = r->p[0].old_w = be32(img + r->p[0].off);
    if ((x & 0x007ffffcu) != (0x2d0u << 7 | 0x28u)) NO("width check is 0x%08x", x);
    r->p[0].new_w = (x & ~0x7fff80u) | 0x500u << 7;
    x = r->p[1].old_w = be32(img + r->p[1].off);
    if ((x & 0x007ffffcu) != (0x2eu << 7 | 0x28u)) NO("SPS width check is 0x%08x", x);
    r->p[1].new_w = (x & ~0x7fff80u) | 0x33u << 7;
    x = r->p[2].old_w = be32(img + r->p[2].off);
    if ((x & ~0x007c0001u) != 0x274u) NO("late-frame store is 0x%08x", x);
    r->p[2].new_w = x & 1;
    if (!(o = va_off(&f, f.v[F_SITE_READY]))) NO("AVPipeReady outside the code");
    for (i = 0; i < 7; i++) {
        x = f.v[F_FIRST_PTS];
        r->p[3 + i].off = o + 4 * i; r->p[3 + i].old_w = be32(img + o + 4 * i);
        r->p[3 + i].new_w = i == 0 ? 0x01800028u | (x & 0xffff) << 7 : i == 1 ? 0x01800068u | x >> 16 << 7 : kReady[i - 2];
    }
    memcpy(syms, f.v, NSYM * sizeof *syms);
    printf("FIND image %s: all addresses found, blob memory 0x%08x..0x%08x\n", r->name, r->slot_lo, r->slot_hi);
    return 0;
}
#undef NO
