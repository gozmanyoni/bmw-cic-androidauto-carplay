#!/usr/bin/env python3
"""dspload's fit and find on the PC: the one DSP blob with the car's addresses, and the search for them.

  test_dspload.py [h264blob_any.bin [dvd_dm642.bin]]

Without arguments: dspload compiles and its generated address list is current. With the blob (tools/build.sh dsp:
build/dsp/any) and the stock 2363004 image (extract_fs0.py): the search finds what the kImg row says, also after code and data
are moved about as another build would, never gives a wrong address for damaged images, and fit + patch make the image.
"""
import os
import random
import re
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
GCC = ROOT.parent / 'com/c64avc/gcc'
SRC = ROOT / 'src/dsp'
sys.path.insert(0, str(GCC))
import anyblob  # noqa: E402

NAMES = anyblob.names()
STUBS = {'devctl.h': 'static inline int devctl(int a, int b, void *c, unsigned long d, void *e) { return 0; }\n#define EOK 0\n',
         'sys/pathmgr.h': 'static inline int pathmgr_symlink(const char *a, const char *b) { return -1; }\n'
                          'static inline int pathmgr_unlink(const char *a) { return -1; }\n',
         'sys/sysmgr.h': 'static inline int sysmgr_reboot(void) { return 0; }\n'}


def build(tmp):
    for name, text in STUBS.items():
        (tmp / 'inc' / name).parent.mkdir(parents=True, exist_ok=True)
        (tmp / 'inc' / name).write_text(text)
    exe = tmp / 'dspload'
    (tmp / 'ram.c').write_text('#include <errno.h>\nint ram_fsync(int fd) { (void)fd; errno = ENOSYS; return -1; }\n')   # as /tmp on a CIC
    subprocess.run([os.environ.get('CC', 'cc'), '-std=gnu99', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-Wall', '-Wno-deprecated-declarations', '-Wno-unused-function', f'-I{tmp}/inc', f'-I{SRC}/include', '-DORIG="orig.bin"',
                    '-DBLOB="blob.bin"', '-DAUTO="auto.bin"', '-Dfsync=ram_fsync', str(tmp / 'ram.c'), str(SRC / 'dspload/dspload.c'), '-o', str(exe)], check=True)
    return exe


def run(exe, cwd, *a):
    r = subprocess.run([str(exe), *map(str, a)], cwd=cwd, capture_output=True, text=True)
    assert 'Sanitizer' not in r.stderr and 'runtime error' not in r.stderr, r.stderr[:2000]
    return r.returncode, r.stdout


def found(out):
    return [int(v, 16) for v in re.findall(r'^FIND \d+ (0x[0-9a-f]+)$', out, re.M)]


def move(d, inserts, data):
    """The image as another build might be: inserts {address: bytes} put NOPs before a function, data (lo, hi, shift)
    moves variables; branches, MVKL/MVKH pairs and the pointers in tables follow. Returns the image and old -> new."""
    secs, p = [], 4
    while struct.unpack_from('>I', d, p)[0]:
        n, a = struct.unpack_from('>II', d, p)
        secs.append((a, d[p + 8:p + 8 + n])); p += 8 + (n + 3 & ~3)

    def new(v):
        if data[0] <= v < data[1]:
            return v + data[2]
        for a, b in secs:
            if a >= 0x80000000 and a <= v <= a + len(b):
                return v + sum(k for x, k in inserts.items() if a <= x < a + len(b) and x <= v)
        return v
    touched = [a for a, b in secs if any(a <= x < a + len(b) for x in inserts)]
    out = [d[:4]]
    for a, b in secs:
        code = a >= 0x80000000 and len(b) >= 0x1000
        w = list(struct.unpack('>%dI' % (len(b) // 4), b[:len(b) & ~3]))
        last, src = {}, list(w)
        for i, x in enumerate(src):
            va = a + 4 * i
            if code and x & 0x7c == 0x10:
                disp = x >> 7 & 0x1fffff
                disp -= (disp & 0x100000) << 1
                t = new((va & ~31) + 4 * disp)
                w[i] = x & ~0x0fffff80 | ((t - (new(va) & ~31)) >> 2 & 0x1fffff) << 7
            elif code and x & 0x7c == 0x28:
                last[x >> 23 & 31, x >> 1 & 1] = i
            elif code and x & 0x7c == 0x68:
                j = last.pop((x >> 23 & 31, x >> 1 & 1), None)
                if j is not None and i - j <= 24:
                    v = (x >> 7 & 0xffff) << 16 | src[j] >> 7 & 0xffff
                    if 0x80000000 <= v < 0x82000000:
                        v = new(v)
                        w[j] = src[j] & ~0x7fff80 | (v & 0xffff) << 7
                        w[i] = x & ~0x7fff80 | v >> 16 << 7
            elif a == 0x81971500 and (any(s <= x < s + 0x8000 for s in touched if s != 0x81ec0000) or data[0] <= x < data[1]):
                w[i] = new(x)                                       # .cinit
        parts, at = [], 0
        for x in sorted(x for x in inserts if a <= x < a + len(b)):
            k = (x - a) // 4
            parts += w[at:k] + [0] * (inserts[x] // 4)
            at = k
        body = struct.pack('>%dI' % (len(parts) + len(w) - at), *parts, *w[at:]) + b[len(b) & ~3:]
        out.append(struct.pack('>II', len(body), a) + body + bytes(-len(body) % 4))
    return b''.join(out) + bytes(4), new


def main():
    subprocess.run([sys.executable, str(GCC / 'anyblob.py'), 'header', '--check', str(SRC / 'dspload/img_syms.h')], check=True)
    with tempfile.TemporaryDirectory() as t:
        tmp = Path(t)
        exe = build(tmp)
        print('dspload compiles; img_syms.h is current')
        if len(sys.argv) < 3:
            print('SKIPPED: the search and fit (no blob and stock image given)')
            return
        blob, stock = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).read_bytes()
        assert len(stock) == 2363004 and anyblob.fnv1a(stock) == 0x097e4234, 'not the stock 2363004 image'
        true = anyblob.values(2363004)
        sym = dict(zip(NAMES, true))

        def case(name, img):
            c = tmp / name
            c.mkdir()
            (c / 'orig.bin').write_bytes(img)
            return c

        c = case('stock', stock)
        rc, out = run(exe, c, 'find', 'orig.bin')
        assert rc == 0 and found(out) == true and 'equals what is known' in out, out
        print('the search alone finds everything the kImg row of 2363004 says')

        def install(c, vals):
            """fit and patch over the stock image, then again over the result, as when its link is active"""
            rc, out = run(exe, c, 'fit', blob, 'blob.bin')
            assert rc == 0, out
            addr, raw, rel = anyblob.load(blob)
            want = anyblob.apply(raw, rel, vals)
            assert (c / 'blob.bin').read_bytes() == struct.pack('<5I', anyblob.MAGIC, 1, addr, len(want), anyblob.fnv1a(want)) + want
            rc, out = run(exe, c, 'patch', 'out.bin')
            assert rc == 0 and 'PATCH blob 0x819f70e0' in out, out
            first, stock_ = (c / 'out.bin').read_bytes(), (c / 'orig.bin').read_bytes()
            (c / 'orig.bin').write_bytes(first)
            for a in (('fit', blob, 'blob2.bin'), ('patch', 'out2.bin')):
                rc, out = run(exe, c, *a)
                assert rc == 0, out
            assert (c / 'blob2.bin').read_bytes() == (c / 'blob.bin').read_bytes() and (c / 'out2.bin').read_bytes() == first
            (c / 'orig.bin').write_bytes(stock_)
            return first

        install(c, true)
        assert not (c / 'auto.bin').exists()
        print('fit and patch: 2363004 from its row, the same again over the linked copy')

        moves = [({sym['IMG_DBG_PRINTF']: 0x100}, (0, 0, 0)),
                 ({0x81f18d94: 0x60, sym['IMG_DBG_PRINTF']: 0x100, 0x8197c340: 0x20, 0x81998540: 0x40}, (0, 0, 0)),
                 ({0x81ec0000: 0x200, sym['IMG_PCI_MASTER_WRITE'] & ~31: 0x20}, (0x81900000, 0x8191e880, -0x80)),
                 ({0x81f147e4 - 0x7e4: 0x1000, 0x8197c340: 0x40}, (0x81900000, 0x8191e880, 0x400))]
        for i, (ins, data) in enumerate(moves):
            img, new = move(stock, ins, data)
            c = case(f'moved{i}', img)
            want = [new(v) for v in true]
            rc, out = run(exe, c, 'find', 'orig.bin')
            assert rc == 0 and found(out) == want, out[-3000:]
            install(c, want)
            assert (c / 'auto.bin').exists()
            (c / 'orig.bin').write_bytes(stock)                     # other software on the CIC since: the row wins again
            assert run(exe, c, 'fit', blob, 'blob.bin')[0] == 0 and not (c / 'auto.bin').exists()
        print(f'{len(moves)} images with moved code and data, unknown to dspload: all addresses right, fit and patch work')

        img, _ = move(stock, {sym['IMG_SEM_PEND']: 0x40}, (0, 0, 0))
        rc, out = run(exe, case('link', img), 'find', 'orig.bin')
        assert rc == 1 and 'do not fit together' in out and not found(out), out
        print('a distance that is the same in all five images is not: refused')

        def damaged(seed):
            r = random.Random(seed)
            b = bytearray(stock)
            for _ in range(r.choice((1, 3, 30))):
                n = r.choice((4, 64, 4096, 65536))
                o = r.randrange(0x3fd34, len(b) - n - 4) & ~3
                kind = r.randrange(3)
                if kind == 0:
                    b[o:o + n] = r.randbytes(n)
                elif kind == 1:
                    q = r.randrange(0x3fd34, len(b) - n - 4) & ~3
                    b[o:o + n] = b[q:q + n]
                else:                                               # a changed constant: the kind of error votes must catch
                    for q in range(o, o + n, 4):
                        w, = struct.unpack_from('>I', b, q)
                        if w & 0x3c == 0x28:
                            struct.pack_into('>I', b, q, w ^ 1 << r.randrange(9, 23))
            c = case(f'bad{seed}', bytes(b))
            rc, out = run(exe, c, 'find', 'orig.bin')
            (c / 'orig.bin').unlink()
            return rc, found(out) == true

        with ThreadPoolExecutor(4) as pool:
            res = list(pool.map(damaged, range(400)))
        accepted = [ok for rc, ok in res if rc == 0]
        assert all(accepted), 'a wrong address was accepted'
        print(f'400 damaged images: {len(res) - len(accepted)} refused, {len(accepted)} accepted, those with the right addresses')

        c = case('noblob', stock)
        bad = bytearray(blob.read_bytes()); bad[5000] ^= 1
        (c / 'bad.bin').write_bytes(bad)
        rc, out = run(exe, c, 'fit', 'bad.bin', 'blob.bin')
        assert rc == 6 and not (c / 'blob.bin').exists(), out
        print('a damaged blob file is refused')


if __name__ == '__main__':
    main()
