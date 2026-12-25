"""Puts the kernels of kernels.s into the copies of our C that the GCC build compiles (ti2gcc.py calls apply()).

Each entry names the C a kernel was written from. That text is checked by a hash: when somebody changes it, the build stops
here until the kernel (gen_la.py) has been looked at and the hash is renewed; it does not build a blob that differs from
its source. The C itself stays the definition, and the TI build does not see any of this.
"""
import hashlib

ROWS = ('const uint8_t *restrict pa, const uint8_t *restrict pb, const uint8_t *restrict pc,\n'
        '                 uint8_t *restrict qa, uint8_t *restrict qb, uint32_t n, ')
P = '(uint32_t)'


def decl(*names):
    return ''.join(f'extern void {n}(uint32_t *k, int32_t n);\n' for n in names)


def rp():
    out = decl(*(f'k_rp_{i}' for i in range(4)))
    for i in range(4):
        out += (f'static void rp_{i}({ROWS}uint32_t rc)\n{{\n    uint32_t k[] = {{ 0x01010101u, rc, {P}pa, {P}pb, {P}pc, '
                f'{P}qa, {P}qb }};\n    k_rp_{i}(k, (int32_t)n);\n}}\n')
    return out


def gx():
    out = decl(*(f'k_gx_{i}' for i in range(4)))
    for i in range(4):
        out += (f'static void gx_{i}({ROWS}const gen_k_t *g)\n{{\n    uint32_t k[] = {{ g->k1, g->k2, g->ke, {P}g->kt1, '
                f'{P}g->kt2, {P}g->kte, {P}g->ky2,\n                     {P}pa, {P}pb, {P}pc, {P}qa, {P}qb }};\n'
                f'    k_gx_{i}(k, (int32_t)n);\n}}\n')
    return out


def fl():
    names = [f'{i}{s}' for s in ('', 's') for i in range(4)]
    out = decl(*(f'k_fl_{n}' for n in names))
    for n in names:
        out += (f'static void fl_{n}({ROWS}uint32_t *restrict sum)\n{{\n    uint32_t k[] = {{ F2L_YM, F2L_YC, F2L_YK, F2L_CM, '
                f'F2L_CC, F2L_CK, {P}pa, {P}pb, {P}pc, {P}qa, {P}qb,\n                     sum[0], sum[1], sum[2], sum[3] }};\n'
                f'    k_fl_{n}(k, (int32_t)n);\n    sum[0] = k[11]; sum[1] = k[12]; sum[2] = k[13]; sum[3] = k[14];\n}}\n')
    return out


TOUCH = '''        if (e == 8u) {      /* straight-line, so that the loads overlap as in the pipelined loop */
            const volatile uint8_t *va = a + 64u * i, *vb = b + 64u * i, *vc = c + 64u * i;
            s += (uint32_t)va[0] + vb[0] + vc[0] + va[64] + vb[64] + vc[64] + va[128] + vb[128] + vc[128] +
                 va[192] + vb[192] + vc[192] + va[256] + vb[256] + vc[256] + va[320] + vb[320] + vc[320] +
                 va[384] + vb[384] + vc[384] + va[448] + vb[448] + vc[448];
            continue;
        }
        #pragma MUST_ITERATE(1, 8, 1)
'''
SUM = '''    uint32_t k[] = { (uint32_t)pa, (uint32_t)pb, (uint32_t)pc, sum[0], sum[1], sum[2], sum[3] };
    extern void k_sum(uint32_t *k, int32_t n);
    k_sum(k, (int32_t)n);
    sum[0] = k[3]; sum[1] = k[4]; sum[2] = k[5]; sum[3] = k[6];
}
'''
HUP = '''{
    uint32_t k[] = { (uint32_t)s, 0x00200020u, (uint32_t)t, (uint32_t)d };
    extern void k_hup(uint32_t *k, int32_t n);
    k_hup(k, (int32_t)(PAIRS / 2u));
}
'''
HS_Y = '''            (void)j;
            {
                uint32_t k[] = { (uint32_t)s, 64u, (uint32_t)tb, (uint32_t)(tb + 1), (uint32_t)dd };
                extern void k_hs_y(uint32_t *k, int32_t n);
                k_hs_y(k, n);
            }
'''
HS_UV = '''            (void)j;
            {
                uint32_t k[] = { (uint32_t)s, 64u, (uint32_t)tb, (uint32_t)(tb + 1), (uint32_t)du, (uint32_t)dv };
                extern void k_hs_uv(uint32_t *k, int32_t n);
                k_hs_uv(k, n);
            }
'''
WP = decl('k_wp4', 'k_wp8', 'k_wp16') + '''
/* rows of bytes whose even ones have weight w0, offset o0, the odd ones w1, o1. 0: not done, the C has to */
static C64_NOINLINE int wp_rows(uint8_t *d, uint32_t stride, int bytes, int h, int32_t w0, int32_t o0, int32_t w1,
                                int32_t o1, int log2_wd)
{
    int32_t one = (int32_t)1 << log2_wd;
    uint32_t rnd = (uint32_t)(one >> 1), k[9];
    if (w0 == one && w1 == one && o0 == 0 && o1 == 0)
        return 1;               /* the default weights: every byte stays (128 does not fit in MPYSU4 either) */
    if (w0 < -128 || w0 > 127 || w1 < -128 || w1 > 127 || o0 < -128 || o0 > 127 || o1 < -128 || o1 > 127 ||
        log2_wd < 0 || log2_wd > 7 || (stride & 7u) || h <= 0)
        return 0;
    k[0] = ((uint32_t)w0 & 0xffu) | ((uint32_t)w1 & 0xffu) << 8;
    k[0] |= k[0] << 16;
    k[1] = rnd | rnd << 16;
    k[2] = (uint32_t)log2_wd;
    k[3] = ((uint32_t)o0 & 0xffffu) | (uint32_t)o1 << 16;
    k[4] = stride >> 3;
    k[5] = k[6] = (uint32_t)d;
    k[7] = k[8] = (uint32_t)(d + 8);
    if (bytes == 16)
        k_wp16(k, h);
    else if (bytes == 8)
        k_wp8(k, h);
    else if (bytes == 4) {
        k[4] = stride >> 2;
        k_wp4(k, h);
    } else
        return 0;
    return 1;
}
'''
MEMSET = '''    if (n >= 64) {
        extern void k_set64(uint32_t *k, int32_t n);
        uint32_t a[2];
        a[0] = w;
        do {                        /* 2 KB at most with interrupts off, as below */
            m = n >> 6;
            if (m > 32)
                m = 32;
            a[1] = (uint32_t)d;
            k_set64(a, (int32_t)m);
            d += m << 6;
            n -= m << 6;
        } while (n >= 64);
    }
'''
MEMCPY = '''    if (n >= 64u) {
        extern void k_copy8(uint32_t *k, int32_t n);
        do {                        /* 2 KB at most with interrupts off */
            uint32_t k[2], m = n >> 3;
            if (m > 256u)
                m = 256u;
            k[0] = (uint32_t)s;
            k[1] = (uint32_t)d;
            k_copy8(k, (int32_t)m);
            s += m << 3;
            d += m << 3;
            n -= m << 3;
        } while (n >= 64u);
    }
'''

# file: (first text of the C region, the text after it, hash of the region, how, new text)
#   replace: the region goes;  before: the region stays, the new text comes before it;  body: it comes after the first text;
#   after: nothing changes, only the check
EDITS = {
    'yuvpack.c': [
        # 104 iterations hold an 832 pixel row, at 16 cycles still below TI's 2000 cycles without interrupts
        ('#define CHUNK  80u', '     /* iterations', '7b974871', 'replace', '#define CHUNK  104u'),
        ('        #pragma MUST_ITERATE(1, 8, 1)\n', '        for (k = i;', '8ca67d3f', 'replace', TOUCH),
        ('#define LSW_N(x)', '/* ---- general: per block', 'a6ba4f5f', 'replace', rp()),
        ('#define G_BLOCK(', '/* the general loop\'s constants', 'be84c610', 'replace', ''),
        ('#define G_FUNC_HEAD', '/* The source sum (yuvpack_rows_sum)', '6dd83c3a', 'replace', gx()),
        ('#define SRC_SUM(', '/* ---- full -> limited (X_F2L)', '54e82d31', 'replace', ''),
        ('/* ---- full -> limited (X_F2L)', '/* a pair word from the luma products', '523e0701', 'after', ''),
        ('/* a pair word from the luma products', 'typedef void (*fl_fn)', '1cb13c28', 'replace', fl()),
        ('    uint32_t i, h0 = sum[0], h1 = sum[1], h2 = sum[2], h3 = sum[3];\n    #pragma',
         '\n/* the source sum of row pairs', '09d7373d', 'replace', SUM),
    ],
    'hup.c': [('{\n    uint32_t j;\n    #pragma MUST_ITERATE(64, 64, 64)', '\nvoid hup_tile(', '546777f6', 'replace', HUP)],
    'hscale.c': [
        ('            #pragma MUST_ITERATE(1, HSCALE_PIECE, 1)\n            for (j = 0; j < n; j++) {\n'
         '                long long e = _mem8_const(&tb[2 * j]);\n                dd[j]',
         '        }\n    }\n    for (x = hi + 1; x < t->wout; x++)\n        dst[x]', 'ea2d7967', 'replace', HS_Y),
        ('            #pragma MUST_ITERATE(1, HSCALE_PIECE, 1)\n            for (j = 0; j < n; j++) {\n'
         '                long long e = _mem8_const(&tb[2 * j]);\n                long long p',
         '        }\n    }\n    for (x = hi + 1; x < t->wout; x++) {', 'afae002a', 'replace', HS_UV),
    ],
    'c64avc_mc.c': [
        ('static C64_NOINLINE void apply_wp_luma(', '    int x, y;\n    if (log2_wd >= 1) {', '106a10d4', 'before', WP),
        ('                                       int32_t weight, int32_t offset, int log2_wd)\n{\n',
         'static C64_NOINLINE void apply_wp_chroma_nv12(', '6777359e', 'body',
         '    if (wp_rows(dst, stride, w, h, weight, offset, weight, offset, log2_wd))\n        return;\n'),
        ('                                              int32_t w_cr, int32_t o_cr, int log2_wd)\n{\n',
         '/*\n * Motion-compensate one partition', '8d7429a9', 'body',
         '    if (wp_rows(dst_uv, stride, 2 * cw, ch, w_cb, o_cb, w_cr, o_cr, log2_wd))\n        return;\n'),
    ],
    'libc_min.c': [('    /* unaligned doublewords, 256 (2 KB)', '    if (n & 4) {', 'a6cdf5f4', 'before', MEMSET)],
    'libc_gcc.c': [('    for (; n >= 32u;', '    for (; n >= 4u;', 'c8bc358f', 'before', MEMCPY)],
}


def apply(name, text, check=True):
    for first, end, want, how, new in EDITS.get(name, ()):
        if text.count(first) != 1:
            raise SystemExit(f'kernels/glue.py: {name}: "{first.strip().splitlines()[0][:60]}" is there {text.count(first)} times')
        i = text.index(first)
        j = text.index(end, i + len(first))
        region = text[i:j]
        got = hashlib.sha256(region.encode()).hexdigest()[:8]
        if got != want:
            msg = f'kernels/glue.py: {name}: the C at "{first.strip().splitlines()[0][:60]}" is not the text its kernel was written from ({got})'
            if check:
                raise SystemExit(msg)
            print(msg)
        if how == 'replace':
            region = new
        elif how == 'before':
            region = new + region
        elif how == 'body':
            region = first + new + region[len(first):]
        text = text[:i] + region + text[j:]
    return text


if __name__ == '__main__':          # print the hashes: glue.py FILE.c...
    import sys
    for f in sys.argv[1:]:
        apply(f.rsplit('/', 1)[-1], open(f, encoding='utf-8').read(), False)
