#!/usr/bin/env python3
"""hmifind on the PC: the search for the addresses CPPlugin needs in an HmiMain that iba_profiles.h does not list.

  test_hmifind.py [HmiMain]        (or HMIMAIN=...; aa/tools/hmi_profile.py --extract gets one out of a flash dump)

Without a file: hmifind compiles, refuses what is no HmiMain, the result file's check holds, and the distances the search
insists on are those of the listed builds. With one: the search finds what the build's own table says, also after code
and data are moved about as another build would, and for damaged or altered copies it refuses or is right, never wrong.
"""
import os
import random
import re
import struct
import subprocess
import sys
import tempfile
import time
from array import array
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'src'
NAMES = [n for m in ('CODE', 'DATA', 'CAM') for n in re.findall(
    r'X\((\w+), 0x|X\((\w+), 0\)', re.search(r'#define HMI_AUTO_%s\(X\)(.*?)\n(?!\s+X)' % m, (SRC / 'plugin/hmi_auto.h').read_text(), re.S)[1])]
NAMES = [a or b for a, b in NAMES]
ID = {n: i for i, n in enumerate(NAMES)}
BASE = 0x08040000

# Runs the search on many altered copies in one process: a line per case, "offset:hexbytes ..." (file offsets).
HARNESS = r'''
#define main hmifind_main
#include "hmifind.c"
#undef main
int main(int argc, char **argv)
{
    static struct hf f; static u32 v[HA_N]; static char line[1 << 16]; long n; int i;
    unsigned char *d = read_file(argv[1], &n), *w = malloc(n);
    if (!d || !w) return 1;
    memcpy(w, d, n);
    while (fgets(line, sizeof line, stdin)) {
        char *p = line; int bad; long at[4096]; int k = 0, len[4096];
        while (*p && *p != '\n') {
            long o = strtol(p, &p, 10); int c = 0; unsigned x;
            for (p++; sscanf(p, "%2x", &x) == 1 && *p != ' ' && *p != '\n'; p += 2) w[o + c++] = x;
            at[k] = o; len[k++] = c;
            while (*p == ' ') p++;
        }
        bad = hf_open(&f, w, n) || hf_find(&f, v);
        if (bad) printf("REFUSED %s\n", f.why);
        else {
            struct HmiAuto r; hf_result(&f, v, &r);
            printf(hmi_auto_ok(&r, sizeof r) ? "FOUND" : "BADFILE");
            for (i = 0; i < HA_N; i++) printf(" %x", v[i]);
            printf(" |");
            for (i = 0; i < 3; i++) { int h = i == 0 ? HA_ADDL : i == 1 ? HA_ADDP : HA_DRAW; fn_read(&f, v[h], &g_a); printf(" %x", fn_call(&g_a, 0)); }
            puts("");
        }
        while (k--) memcpy(w + at[k], d + at[k], len[k]);
    }
    return 0;
}
'''

CHECK = r'''
#undef NDEBUG
#include <assert.h>
#include <string.h>
#include "hmi_auto.h"
int main(void)
{
    static struct HmiAuto a, b; unsigned i;
    memset(&a, 0, sizeof a);
    a.magic = HMI_AUTO_MAGIC; a.version = HMI_AUTO_VERSION; a.size = sizeof a;
    for (i = 0; i < HA_N; i++) a.addr[i] = 0x08100000 + 4 * i;
#define SEAL(x) ((x).fnv = hmi_auto_fnv(&(x), sizeof (x) - 4))
    SEAL(a);
    assert(hmi_auto_ok(&a, sizeof a) && !hmi_auto_ok(&a, sizeof a - 1) && !hmi_auto_ok(&a, 0));
    for (i = 0; i < 8 * sizeof a; i++) { b = a; ((unsigned char *)&b)[i / 8] ^= 1 << i % 8; assert(!hmi_auto_ok(&b, sizeof b)); }
    b = a; b.addr[HA_BUILD] = 0; SEAL(b); assert(!hmi_auto_ok(&b, sizeof b));
    b = a; b.addr[HA_BUILD] |= 1; SEAL(b); assert(!hmi_auto_ok(&b, sizeof b));
    b = a; b.version++; SEAL(b); assert(!hmi_auto_ok(&b, sizeof b));
    return 0;
}
'''


def cc(tmp, src, out, *more):
    subprocess.run([os.environ.get('CC', 'cc'), '-std=gnu99', *more, '-Wall', '-Wno-unused-function', f'-I{SRC}/hmifind', f'-I{SRC}/plugin',
                    str(src), '-o', str(tmp / out)], check=True)
    return tmp / out


def tables():
    """{profile name: ({reference address: address}, standard layout)}, {profile name: camera row}"""
    t = (SRC / 'plugin/iba_profiles.h').read_text()
    tab = {m[1]: {int(a, 16): int(b, 16) for a, b in re.findall(r'\{0x([0-9a-f]+)UL, 0x([0-9a-f]+)UL\}', m[2])}
           for m in re.finditer(r'(kXlat\w+)\[\] = \{(.*?)\n\};', t, re.S)}
    prof = {n: (tab.get(x, {}), rest.replace(' ', '') == '0,0,0')
            for n, x, rest in re.findall(r'\{"([^"]+)", (\w+), [^,]+, \w+, [^,]+, ([^}]+)\}', t)}
    cam = {n: [int(v, 16) for v in r] for n, *r in re.findall(
        r'\{"([^"]+)", 0x(\w+)UL, 0x(\w+)UL, 0x(\w+)UL, 0x4f222fe6UL, 0x88015041UL, 0x(\w+)UL, 0x(\w+)UL, \d\}', (SRC / 'plugin/cpl_hmi.cpp').read_text())}
    return prof, cam


def reference():
    h = (SRC / 'plugin/hmi_auto.h').read_text()
    return {n: int(a, 16) for n, a in re.findall(r'X\((\w+), (0x\w+)\)', h)}


def distances():
    h = (SRC / 'hmifind/hmi_find.h').read_text()
    return [(a, b, {int(d, 0), int(e, 0) or int(d, 0)}) for a, b, d, e in re.findall(r'\{HA_(\w+), HA_(\w+), (-?\w+), (\w+)\}', h)]


def check_tables():
    prof, cam = tables()
    ref, dist = reference(), distances()
    assert len(prof) == 22 and len(cam) == 22 and len(dist) == 13 and len(NAMES) == 34, (len(prof), len(cam), len(dist), len(NAMES))
    fit = []
    for name, (x, std) in prof.items():
        v = {n: x.get(a, a) for n, a in ref.items()}
        v.update(zip(('APPMGR', 'APP_VPTR', 'COMMIT', 'DRAW_BEGIN', 'DRAW_END'), cam[name]))
        ok = all(v[b] - v[a] in d for a, b, d in dist)
        assert ok == std, name
        fit.append(ok)
    print(f'tables: the {len(dist)} distances hold in the {sum(fit)} listed builds of the usual layout, and refuse the other {len(fit) - sum(fit)}')


def segs(d):
    ph, n = struct.unpack_from('<I', d, 28)[0], struct.unpack_from('<H', d, 44)[0]
    p = [struct.unpack_from('<8I', d, ph + 32 * i) for i in range(n)]
    t = next(x for x in p if x[0] == 1 and x[6] & 1)
    return ph, p, t, next(x for x in p if x[0] == 1 and not x[6] & 1), next(x for x in p if x[0] == 2)


def dyn(d):
    _, _, t, w, y = segs(d)
    return dict(struct.unpack_from('<2I', d, y[1] + 8 * i) for i in range(y[4] // 8 - 1, -1, -1))


def moved(src, out, inserts):
    """The HmiMain as another build might be: inserts {function address: bytes} put NOPs before it (all together a
    multiple of 4096); every call, GOT distance, text address, pointer, symbol and relocation follows."""
    d = Path(src).read_bytes()
    ph, phs, t, w, _ = segs(d)
    total = sum(inserts.values())
    assert total % 4096 == 0 and t[1] == 0
    cuts = sorted(inserts)
    dt = dyn(d)
    tend, dend = t[2] + t[4], w[2] + w[5]

    def new(v):
        if v >= w[2]:
            return v + total
        s = 0
        for c in cuts:
            if v < c:
                break
            s += inserts[c]
        return v + s
    lo, code_end = cuts[0], max(c for c in [struct.unpack_from('<2I', d, dt[6] - t[2] + 16 * i)[1] for i in range(struct.unpack_from('<I', d, dt[4] - t[2] + 4)[0])] if c < tend) + 0x2000
    got = dt[3]
    b = bytearray(d)
    hw = array('H', d[:t[4] & ~1])
    reloc_from = min(dt[17] if 17 in dt else tend, tend)
    # the text's literals, by how the code uses them
    first = (struct.unpack_from('<I', d, 24)[0] - t[2]) // 2
    done = {}
    reg = [None] * 16
    for i in range(first, min(code_end - t[2], t[4] - 64) // 2):
        x = hw[i]
        top = x >> 12
        if top == 0xd:
            pc = t[2] + 2 * i
            p = (pc & ~3) + 4 + (x & 255) * 4
            reg[x >> 8 & 15] = p
            done.setdefault(p, None)
        elif x & 0xf0ff == 3:
            p = reg[x >> 8]
            if p:
                pc = t[2] + 2 * i
                lit = struct.unpack_from('<I', d, p - t[2])[0]
                to = pc + 4 + lit & 0xffffffff
                if t[2] <= to < tend and pc - p < 0 and pc > p - 0x500:
                    done[p] = new(to) - new(pc) - 4 & 0xffffffff
        elif x >> 8 == 0xc7 and hw[i + 1] >> 8 == 0xdc:
            pc = t[2] + 2 * i
            m = (pc & ~3) + 4 + (x & 255) * 4
            p = (pc + 2 & ~3) + 4 + (hw[i + 1] & 255) * 4
            if m + struct.unpack_from('<I', d, p - t[2])[0] == got:
                done[p] = new(got) - new(m)
    for p, v in done.items():
        if p + 4 > tend:
            continue
        o = p - t[2]
        if v is None:
            lit = struct.unpack_from('<I', d, o)[0]
            g = got + lit & 0xffffffff
            if lit >> 24 == 0xff and t[2] <= g < tend:
                v = new(g) - new(got) & 0xffffffff
            elif t[2] <= lit < dend and lit >= 0x08100000:
                v = new(lit)
            else:
                continue
        struct.pack_into('<I', b, o, v)
    for o in range(w[1], w[1] + (w[4] & ~3), 4):              # vtables, GOT, dynamic section
        v = struct.unpack_from('<I', d, o)[0]
        if lo <= v < dend:
            struct.pack_into('<I', b, o, new(v))
    so = dt[6] - t[2]
    for i in range(struct.unpack_from('<I', d, dt[4] - t[2] + 4)[0]):
        v = struct.unpack_from('<I', d, so + 16 * i + 4)[0]
        if v >= lo:
            struct.pack_into('<I', b, so + 16 * i + 4, new(v))
    ro = dt[7] - t[2]
    for i in range(dt[8] // 12):
        v, _, add = struct.unpack_from('<3I', d, ro + 12 * i)
        struct.pack_into('<I', b, ro + 12 * i, new(v))
        if lo <= add < dend:
            struct.pack_into('<I', b, ro + 12 * i + 8, new(add))
    assert max(dt[k] for k in (4, 5, 6, 7)) < lo
    for i, p in enumerate(phs):
        q = list(p)
        if p[1] > 0 or p[0] in (1, 2):
            if p[0] == 1 and p[6] & 1:
                q[4] += total; q[5] += total
            elif p[2] >= w[2]:
                q[1] += total; q[2] += total; q[3] += total
        struct.pack_into('<8I', b, ph + 32 * i, *q)
    parts, at = [], 0
    for c in cuts:
        parts += [bytes(b[at:c - t[2]]), b'\x09\x00' * (inserts[c] // 2)]
        at = c - t[2]
    parts.append(bytes(b[at:]))
    Path(out).write_bytes(b''.join(parts))
    return {c: inserts[c] for c in cuts}, w[2], total


def new_of(v, cuts, dva, total):
    return v + total if v >= dva else v + sum(k for c, k in cuts.items() if c <= v)


def main():
    began = time.time()
    img = sys.argv[1] if len(sys.argv) > 1 else os.environ.get('HMIMAIN')
    check_tables()
    with tempfile.TemporaryDirectory() as t:
        tmp = Path(t)
        (tmp / 'check.c').write_text(CHECK)
        (tmp / 'harness.c').write_text(HARNESS)
        san = ('-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all')
        with ThreadPoolExecutor() as ex:
            jobs = [ex.submit(cc, tmp, SRC / 'hmifind/hmifind.c', 'hmifind', *san, '-Werror'), ex.submit(cc, tmp, tmp / 'check.c', 'check', *san),
                    ex.submit(cc, tmp, tmp / 'harness.c', 'harness', *san)]
            exe, check, harness = (j.result() for j in jobs)
        subprocess.run([check], check=True)

        def run(*a):
            r = subprocess.run([str(exe), *map(str, a)], capture_output=True, text=True)
            assert not r.stderr, r.stderr[:2000]
            return r.returncode, r.stdout
        elf = b'\x7fELF\1\1\1' + bytes(9) + struct.pack('<HHIIIIIHHH', 2, 42, 1, BASE, 52, 0, 0, 52, 32, 3) + bytes(0x2000)
        for i, junk in enumerate((b'', b'x', bytes(0x3000), elf, elf[:4096], b'\x7fELF' + random.Random(1).randbytes(0x4000))):
            (tmp / 'junk').write_bytes(junk)
            rc, out = run('write', tmp / 'junk', tmp / 'junk.bin')
            assert rc == (2 if not junk else 1) and not (tmp / 'junk.bin').exists(), (i, rc, out)
        assert run('check', tmp / 'none')[0] == 2
        if not img:
            print('test_hmifind OK (no HmiMain given: the search itself was not tested)')
            return

        rc, out = run('find', img)
        assert rc == 3, out
        truth = [int(x, 16) for x in re.findall(r'^ADDR \d+ (\w+)$', out, re.M)]
        name = re.search(r'^HMI_LISTED (.*)$', out, re.M)
        prof, cam = tables()
        if name:
            x, ref = prof[name[1]][0], reference()
            for n, a in ref.items():
                assert truth[ID[n]] == x.get(a, a) or f'SAME_CODE {ID[n]} ' in out, n
            assert truth[ID['APPMGR']:ID['UNITS']] == cam[name[1]]
            print(f'{name[1]}: found, as its table')
            rc, out = run('write', img, tmp / 'listed.bin')
            assert rc == 0 and not (tmp / 'listed.bin').exists(), 'a listed build gets no result file'
        d = Path(img).read_bytes()
        _, _, ts, ds, _ = segs(d)

        # moved about: before the first function of each group the distances span, then inside a group
        T = {n: truth[i] for n, i in ID.items()}
        groups = [T[n] for n in ('CTOR', 'STREAM_DTOR', 'DRAW', 'FACTORY', 'SVC_ERR', 'PUT', 'PROCUNIT', 'EXEC_ADD', 'ROLE')]
        rnd = random.Random(5)
        plans = []
        for k in range(3):
            ins = {g: 4 * rnd.randrange(1, 700) for g in groups}
            ins[groups[0]] += -sum(ins.values()) % 4096
            plans.append((ins, True))
        for a in ('BUILD', 'SEND', 'REMOVE'):
            plans.append(({T[a]: 4096}, False))
        with ProcessPoolExecutor() as ex:
            futs = [ex.submit(moved, img, tmp / f'moved{i}', p) for i, (p, _) in enumerate(plans)]
            infos = [f.result() for f in futs]
        with ThreadPoolExecutor() as ex:
            res = list(ex.map(lambda i: run('find', tmp / f'moved{i}'), range(len(plans))))
        for i, ((_, want), info, (rc, out)) in enumerate(zip(plans, infos, res)):
            got = [int(x, 16) for x in re.findall(r'^ADDR \d+ (\w+)$', out, re.M)]
            if want:
                assert rc == 3 and got == [new_of(v, *info) for v in truth], (i, out)
                rc, out = run('write', tmp / f'moved{i}', tmp / f'm{i}.bin')
                assert rc == 3 and 'HMI_LISTED' not in out and (tmp / f'm{i}.bin').stat().st_size > 900, out
            else:
                assert rc == 1, (i, out)
        print(f'moved copies: {sum(w for _, w in plans)} found with the right addresses (not listed any more), {sum(not w for _, w in plans)} with a changed distance refused')

        # damaged and altered copies: refused or right
        def off(va):
            return va - ts[2] + ts[1] if va < ds[2] else va - ds[2] + ds[1]
        copies = {ID['ADDL'], ID['ADDP'], ID['DRAW']}
        cases = []
        code = [v for v in truth if v < ts[2] + ts[4]]
        vts = [int(m, 16) for m in re.findall(r'0x\w+', ' '.join(hex(T[n]) for n in ('BUILD_VPTR', 'EXEC_VPTR', 'APP_VPTR')))]
        for _ in range(320):                                  # some words of the functions, in them or just behind
            e = []
            for _ in range(rnd.choice((1, 1, 2, 8))):
                e.append((off(rnd.choice(code)) + 2 * rnd.randrange(0, 160), rnd.randbytes(2)))
            cases.append(e)
        for _ in range(120):                                  # another function in a vtable, another pointer
            e = [(off(rnd.choice(vts)) + 4 * rnd.randrange(-2, 22), struct.pack('<I', rnd.choice(code) if rnd.random() < .7 else rnd.randrange(ts[2], ts[2] + ts[4]) & ~3))]
            cases.append(e)
        dtab = dyn(d)
        for _ in range(80):                                   # symbols, relocations, headers, dynamic section
            k = rnd.randrange(4)
            o = (off(dtab[6]) + rnd.randrange(16 * 20000), off(dtab[7]) + rnd.randrange(dtab[8]), rnd.randrange(0, 0x100), segs(d)[4][1] + rnd.randrange(160))[k]
            cases.append([(o, rnd.randbytes(4))])
        for _ in range(60):                                   # a function's start copied over another place
            a = rnd.choice(code)
            to = rnd.randrange(ts[2] + 0x200000, ts[2] + 0xc00000) & ~3
            cases.append([(off(to), d[off(a):off(a) + 32 * rnd.choice((1, 4, 16))])])
        for old, w_ in ((0x6c8, 0x6d0), (0x760, 0x758), (0x890, 0x888), (0x754, 0x74c)):      # a member moved, everywhere
            e, p, pat = [], -1, struct.pack('<H', old)
            while (p := d.find(pat, p + 1, ts[4])) >= 0 and len(e) < 4000:
                if p % 2 == 0 and off(T['FACTORY']) - 0x100 <= p <= off(T['FACTORY']) + 0x1400:
                    e.append((p, struct.pack('<H', w_)))
            if e:
                cases.append(e)
        lines = [' '.join(f'{o}:{b.hex()}' for o, b in c) for c in cases]
        n = min(8, os.cpu_count() or 2)
        with ThreadPoolExecutor(n) as ex:
            parts = list(ex.map(lambda k: subprocess.run([str(harness), img], input='\n'.join(lines[k::n]) + '\n', capture_output=True, text=True), range(n)))
        right = refused = 0
        base = None
        for k, r in enumerate(parts):
            assert r.returncode == 0 and not r.stderr, r.stderr[:2000]
            outs = r.stdout.splitlines()
            assert len(outs) == len(lines[k::n])
            for line, case in zip(outs, lines[k::n]):
                if line.startswith('REFUSED'):
                    refused += 1
                    continue
                assert line.startswith('FOUND'), line
                got = [int(x, 16) for x in line[6:].split('|')[0].split()]
                diff = [NAMES[i] for i in range(len(NAMES)) if got[i] != truth[i] and i not in copies]
                assert not diff, (diff, case, line)
                if [got[i] for i in copies] == [truth[i] for i in copies]:
                    base = line.split('|')[1]
                    right += 1
                    continue
                assert base is None or base == line.split('|')[1], (case, line)     # another copy, the same callee
                right += 1
        print(f'altered copies: {len(cases)}, refused {refused}, right {right}, wrong 0')
        cut = [len(d) // 3, ds[1] + ds[4] - 4, ds[1] + 100]     # a file from the flash can end in padding
        for c in cut:
            (tmp / 'cut').write_bytes(d[:c])
            assert run('check', tmp / 'cut')[0] == 1
    print(f'test_hmifind OK ({time.time() - began:.0f} s)')


if __name__ == '__main__':
    main()
