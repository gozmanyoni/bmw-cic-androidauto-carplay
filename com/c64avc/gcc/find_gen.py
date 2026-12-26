#!/usr/bin/env python3
"""Make dspload's table for finding the addresses in a DSP image it does not know (cpl/src/dsp/dspload/img_find.h).

  find_gen.py dvd_dm642.bin OUT.h       the stock 2363004 image (cpl/tools/extract_fs0.py gets it from a flash dump)

A pattern is a run of 12 to 32 instruction words around a place that gives an address away: an MVKL/MVKH pair that loads
it, or the start of the function itself. What moves between builds is masked: the constants of pairs that make an SDRAM
address, B displacements, B14-relative offsets. The table has a hash of the masked words, never BMW's code. Every pattern
matches exactly once in this image. Each address gets up to 5 patterns from different places; dspload wants at
least two that agree (or one and a link) and none that disagrees. LINKS are the distances between addresses that are the same in all five known
images, a check that does not come from the patterns.
"""
import bisect
import collections
import struct
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import anyblob  # noqa: E402

IMAGE, IMAGE_FNV = 2363004, 0x097e4234
VOTES = 5
NONE, CONST, DISP, B14 = range(4)
MASK = {NONE: 0xffffffff, CONST: ~0x7fff80 & 0xffffffff, DISP: ~0x0fffff80 & 0xffffffff, B14: ~0x7fff00 & 0xffffffff}
# more places dspload needs, by their address in this image (its kImg row): the first video PTS, and code it changes
EXTRA = {'FIRST_PTS': 0x81908d68, 'SITE_WIDTH': 0x81f147e4, 'SITE_SPS': 0x819527ec, 'SITE_SKIP': 0x81f1bd34,
         'SITE_READY': 0x81f18d94}
# these come from the image's own structure, not from patterns
DERIVED = {'IMG_MAIN_CODE_END'}
# addresses the code reaches from another one: name -> distance from the one it loads
BASES = {'IMG_PCI_EVT1_FXN': (8, 4), 'IMG_TVO_CUR_DISPLAY': (0x84, 0x4c, 0x50)}


def sections(d):
    out, p = [], 4
    while True:
        n, = struct.unpack_from('>I', d, p)
        if not n:
            return out
        out.append((struct.unpack_from('>I', d, p + 4)[0], p + 8, n))
        p += 8 + (n + 3 & ~3)


class Img:
    def __init__(self, d):
        self.d, self.secs = d, sections(d)
        self.code = [s for s in self.secs if s[0] >= 0x80000000 and s[2] >= 0x1000]
        self.w, self.kind, self.refs = {}, {}, collections.defaultdict(list)
        for a, o, n in self.code:
            words = struct.unpack_from('>%dI' % (n // 4), d, o)
            last = {}
            for i, x in enumerate(words):
                va, op = a + 4 * i, x >> 2 & 31
                self.w[va] = x
                if x & 0x7c == 0x10:
                    self.kind[va] = DISP
                elif x & 0x8c == 0x0c:
                    self.kind[va] = B14
                key = (x >> 23 & 31, x >> 1 & 1)
                if op == 0x0a:
                    last[key] = va
                elif op == 0x1a and key in last and va - last[key] <= 96:
                    lo = last.pop(key)               # one MVKH each: a later one belongs to another MVKL
                    v = (x >> 7 & 0xffff) << 16 | self.w[lo] >> 7 & 0xffff
                    if 0x80000000 <= v < 0x82000000:
                        self.kind[lo] = self.kind[va] = CONST
                        self.refs[v].append((lo, va))

    def key(self, va, n):
        """(masked words, kinds) of n words at va, or None outside code"""
        ks = [self.kind.get(va + 4 * i, NONE) for i in range(n)]
        ws = [self.w.get(va + 4 * i) for i in range(n)]
        return None if None in ws else (tuple(x & MASK[k] for x, k in zip(ws, ks)), tuple(ks))


def main(path, out):
    d = Path(path).read_bytes()
    if anyblob.fnv1a(d) != IMAGE_FNV:
        raise SystemExit(f'{path} is not the stock {IMAGE} image')
    im = Img(d)
    index = collections.defaultdict(list)
    for va, x in im.w.items():
        index[x].append(va)

    def matches(va, n):
        """places where the words at va match with its masks, as dspload looks: through the rarest unmasked word"""
        ws, ks = im.key(va, n)
        best = min((i for i in range(n) if ks[i] == NONE), key=lambda i: len(index[ws[i]]), default=None)
        if best is None or len(index[ws[best]]) > 200:
            return None, 99
        hits = 0
        for h in index[ws[best]]:
            b = h - 4 * best
            hits += all(im.w.get(b + 4 * i, -1) & MASK[ks[i]] == ws[i] for i in range(n))
        return best, hits

    def pattern(lo, hi, name, what):
        """a unique window that holds lo..hi; what: ('P', lo, hi, distance) or ('A', address)"""
        for n in (16, 20, 24, 28, 32):
            need = (hi - lo) // 4 + 1
            if need > n:
                continue
            for before in ((n - need) // 2, 0, n - need):
                va = lo - 4 * before
                if im.key(va, n) is None:
                    continue
                best, hits = matches(va, n)
                if hits == 1:
                    ws, ks = im.key(va, n)
                    h = anyblob.fnv1a(b''.join(struct.pack('>I', x) for x in ws))
                    m = [sum(1 << i for i in range(n) if ks[i] in k) for k in ((CONST, B14), (DISP, B14))]
                    if what[0] == 'P':
                        o = (name, (what[1] - va) // 4, (what[2] - va) // 4, what[3])
                    else:
                        o = (name, 255, 255, what[1] - va)
                    return (ws[best], best, n, h, *m, *o)
        return None

    names = anyblob.names()
    vals = dict(zip(names, anyblob.values(IMAGE)))
    table = []
    for name, v in list(vals.items()) + list(EXTRA.items()):
        if name in DERIVED:
            continue
        cand = []
        if v in im.w:                                   # code: the start, then further in
            cand += [(v + o, v + o, ('A', v)) for o in (0, 0x40, 0x80)] if not name.startswith('SITE') or name == 'SITE_READY' \
                else [(v, v, ('A', v)), (v - 0x60, v - 0x60, ('A', v)), (v + 0x60, v + 0x60, ('A', v))]
        for dist in (0,) + BASES.get(name, ()):
            cand += [(lo, hi, ('P', lo, hi, dist)) for lo, hi in im.refs.get(v - dist, [])]
        # spread out: first one of each 4 KB, then the rest
        code = [c for c in cand if c[2][0] == 'A']
        refs = [c for c in cand if c[2][0] == 'P']
        seen, first, rest = set(), [], []
        for c in refs:
            (rest if c[0] >> 12 in seen else first).append(c)
            seen.add(c[0] >> 12)
        step = max(1, len(first) // VOTES)
        order = code[:3] + first[::step] + rest + first
        got, used = [], []
        for lo, hi, what in order:
            if len(got) == VOTES or (code and what[0] == 'A' and sum(g[7] == 255 for g in got) >= (3 if not refs else 2)):
                if len(got) == VOTES:
                    break
                continue
            if any(abs(lo - u) < 0x30 for u in used):
                continue
            p = pattern(min(lo, hi), max(lo, hi), name, what)
            if p:
                got.append(p); used.append(lo)
        print(f'{name:24} {v:#010x}  {len(got)} patterns ({sum(g[7] != 255 for g in got)} loads of it)')
        if not got:
            raise SystemExit(f'{name}: no pattern')
        table += got

    # distances that hold in all five images: each address against the first one before it that it is tied to
    rows = [dict(zip(names, anyblob.values(i))) for i in anyblob.IMAGES]
    links, done = [], []
    for n in names:
        for m in done:
            if len({r[n] - r[m] for r in rows}) == 1:
                links.append((n, m, rows[0][n] - rows[0][m]))
                break
        done.append(n)
    count = collections.Counter(g[6] for g in table)
    tied = {x for a, b, _ in links for x in (a, b)}
    weak = [n for n in count if count[n] < 2 and n not in tied]
    if weak:
        raise SystemExit(f'one pattern and no link: {weak}')
    ids = lambda n: ('F_' if n in EXTRA else 'S_') + n
    t = ['/* Generated by com/c64avc/gcc/find_gen.py from the stock 2363004 image: do not edit. Hashes of masked code, no code. */',
         '#ifndef IMG_FIND_TAB_H', '#define IMG_FIND_TAB_H', '',
         'enum { ' + ', '.join(f'F_{n}' + (' = NSYM' if i == 0 else '') for i, n in enumerate(EXTRA)) + ', NFIND };', '',
         '/* word: an unmasked word of the pattern, at index at; n words, their hash; m1, m2: the masked words; sym;',
         ' * lo, hi: the MVKL and MVKH that load it, and off to add; lo = 255: the address is the pattern\'s start + off */',
         'static const struct { unsigned word; unsigned char at, n; unsigned hash, m1, m2; unsigned char sym, lo, hi; short off; } kPat[] = {']
    t += [f'    {{ 0x{w:08x}u, {b}, {n}, 0x{h:08x}u, 0x{m1:08x}u, 0x{m2:08x}u, {ids(s)}, {lo}, {hi}, {off} }},'
          for w, b, n, h, m1, m2, s, lo, hi, off in table]
    t += ['};', '', '/* a is always b + d in the five known images */',
          'static const struct { unsigned char a, b; int d; } kLink[] = {']
    t += [f'    {{ {ids(a)}, {ids(b)}, {d_} }},' for a, b, d_ in links]
    low = sorted(a for a, _, _ in im.secs if a < 0x80000000)
    t += ['};', '', '/* where the image loads into the internal memory, which the blob shares with it */',
          'static const unsigned kLow[] = { ' + ', '.join(f'0x{a:x}u' for a in low) + ' };', '', '#endif', '']
    Path(out).write_text('\n'.join(t))
    print(f'{len(table)} patterns, {len(links)} links')


if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    main(*sys.argv[1:])
