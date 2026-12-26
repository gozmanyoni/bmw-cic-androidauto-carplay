#!/usr/bin/env python3
"""The one blob for every DSP image: symbols, packing, and the PC's copy of what dspload does with it.

  anyblob.py defsyms IMAGE                    ld arguments: the addresses of a known image (build.sh)
  anyblob.py pack BLOB.elf BLOB.bin OUT       blob + relocation list -> OUT (build.sh IMAGE=any)
  anyblob.py fit ANY.bin IMAGE OUT.bin        the raw blob for a known image, as dspload fit makes it (tests)
  anyblob.py header OUT.h                     the names' order and the known images' values for dspload
  anyblob.py header --check OUT.h             exit 1 if that file is not up to date

The addresses are read from shim_image*.h, their order from shim_image_any.h: nothing is written twice.

OUT, little-endian words: "AAPB", format 2, load address, blob length, FNV-1a of the blob, number of relocations,
number of symbols, FNV-1a of the symbol names (each followed by a zero byte), FNV-1a of the relocations; the blob; the
relocations, two words each: kind << 30 | symbol << 20 | word index in the blob, and the addend.
Kinds: 0 the word is the address, 1 an MVKL's and 2 an MVKH's 16-bit constant (bits 22..7).
"""
import re
import struct
import sys
from pathlib import Path

SHIM = Path(__file__).resolve().parent.parent / 'shim'
IMAGES = (2363004, 2362340, 2362232, 2026684, 2356132)
PREFIX = 'img_any_'
MAGIC, FORMAT = 0x42504141, 2
R_ABS32, R_ABS_L16, R_ABS_H16 = 1, 9, 10            # R_C6000_*: elf/tic6x.h
KIND = {R_ABS32: 0, R_ABS_L16: 1, R_ABS_H16: 2}


def fnv1a(data):
    h = 2166136261
    for c in data:
        h = ((h ^ c) * 16777619) & 0xffffffff
    return h


def names():
    return re.findall(r'IMG_SYM\((\w+)\);', (SHIM / 'shim_image_any.h').read_text())


def names_fnv():
    return fnv1a(b''.join(n.encode() + b'\0' for n in names()))


def values(image):
    if image == 2356132:
        text = (SHIM / 'shim_image.h').read_text()
        text = text[text.index('\n#else\n'):text.index('\n#endif\n')]
    else:
        text = (SHIM / f'shim_image_{image}.h').read_text()
    d = {m[1]: int(m[2], 16) for m in re.finditer(r'^#define\s+(\w+)\s+0x([0-9a-fA-F]+)u', text, re.M)}
    missing = [n for n in names() if n not in d]
    if missing:
        raise SystemExit(f'anyblob: image {image} has no {", ".join(missing)}')
    return [d[n] for n in names()]


def relocations(elf):
    """[(address, type, symbol name, addend)] of the relocations against image symbols."""
    d = Path(elf).read_bytes()
    if d[:6] != b'\x7fELF\x01\x01':
        raise SystemExit('anyblob: not a little-endian ELF32')
    shoff, = struct.unpack_from('<I', d, 32)
    shentsize, shnum = struct.unpack_from('<HH', d, 46)
    sh = [struct.unpack_from('<10I', d, shoff + i * shentsize) for i in range(shnum)]
    loads = []
    phoff, = struct.unpack_from('<I', d, 28)
    phentsize, phnum = struct.unpack_from('<HH', d, 42)
    for i in range(phnum):
        t, _, va, pa, _, memsz, _, _ = struct.unpack_from('<8I', d, phoff + i * phentsize)
        if t == 1:
            loads.append((va, pa, memsz))
    out = []
    for _, typ, _, _, off, size, link, info, _, ent in sh:
        if typ == 9:
            raise SystemExit('anyblob: REL section: addends expected (RELA)')
        if typ != 4 or not sh[info][2] & 2:          # RELA of a section that is loaded
            continue
        symoff, strsec = sh[link][4], sh[sh[link][6]]
        for p in range(off, off + size, ent):
            va, rinfo, add = struct.unpack_from('<IIi', d, p)
            st = struct.unpack_from('<I', d, symoff + (rinfo >> 8) * 16)[0]
            s = strsec[4] + st
            name = d[s:d.index(b'\0', s)].decode()
            if not name.startswith(PREFIX):
                continue
            pa = [va - v + q for v, q, n in loads if v <= va < v + n]
            if len(pa) != 1:
                raise SystemExit(f'anyblob: relocation at {va:#x} is in {len(pa)} segments')
            out.append((pa[0], rinfo & 0xff, name[len(PREFIX):], add))
    return sorted(out)


def apply(blob, rel, vals):
    """The blob with every relocation set for these symbol values."""
    b = bytearray(blob)
    for w, add in rel:
        kind, sym, off = w >> 30, w >> 20 & 0x3ff, (w & 0xfffff) * 4
        v = vals[sym] + add & 0xffffffff
        old, = struct.unpack_from('<I', b, off)
        if kind:
            c = v & 0xffff if kind == 1 else v >> 16
            v = old & ~0x7fff80 | c << 7
        struct.pack_into('<I', b, off, v)
    return bytes(b)


def pack(elf, binfile, out):
    blob, order = Path(binfile).read_bytes(), names()
    hdr = struct.unpack_from('<9I', blob)
    addr = hdr[7] - len(blob)
    rel = []
    for pa, typ, name, add in relocations(elf):
        off = pa - addr
        if typ not in KIND or off % 4 or not 0 <= off < len(blob):
            raise SystemExit(f'anyblob: {name}: relocation type {typ} at {pa:#x} is not one dspload can apply')
        word, = struct.unpack_from('<I', blob, off)
        if KIND[typ] and word >> 2 & 0x1f != (0x0a if KIND[typ] == 1 else 0x1a):
            raise SystemExit(f'anyblob: {name}: {word:#010x} at {pa:#x} is not an MVKL/MVKH')
        rel.append((KIND[typ] << 30 | order.index(name) << 20 | off // 4, add))
    r = b''.join(struct.pack('<Ii', *x) for x in rel)
    head = struct.pack('<9I', MAGIC, FORMAT, addr, len(blob), fnv1a(blob), len(rel), len(order), names_fnv(), fnv1a(r))
    Path(out).write_bytes(head + blob + r)
    used = {x[0] >> 20 & 0x3ff for x in rel}
    print(f'h264blob_any: 0x{addr:08x}, {len(blob)} bytes, {len(rel)} relocations against {len(used)} of {len(order)} symbols')


def load(path):
    d = Path(path).read_bytes()
    magic, fmt, addr, n, h, nrel, nsym, hn, hr = struct.unpack_from('<9I', d)
    blob, r = d[36:36 + n], d[36 + n:]
    if (magic, fmt, len(r), h, nsym, hn, hr) != (MAGIC, FORMAT, 8 * nrel, fnv1a(blob), len(names()), names_fnv(), fnv1a(r)):
        raise SystemExit(f'{path}: not a good h264blob_any.bin for these sources')
    return addr, blob, [struct.unpack_from('<Ii', r, i) for i in range(0, len(r), 8)]


def header():
    n = names()
    out = ['/* Generated by com/c64avc/gcc/anyblob.py header from com/c64avc/shim/shim_image*.h: do not edit.',
           ' * The addresses h264blob_any.bin is relocated against, in its order, for each known DSP image. */',
           '#ifndef IMG_SYMS_H', '#define IMG_SYMS_H', '', 'enum {']
    out += [f'    S_{x},' for x in n] + ['    NSYM', '};', f'#define SYMS_FNV 0x{names_fnv():08x}u    /* of the names */', '',
            'static const struct { long size; unsigned v[NSYM]; } kSyms[] = {']
    for img in IMAGES:
        v = [f'0x{x:08x}u' for x in values(img)]
        out.append(f'    {{ {img}L, {{')
        out += ['        ' + ', '.join(v[i:i + 8]) + ',' for i in range(0, len(v), 8)]
        out.append('    } },')
    return '\n'.join(out + ['};', '', '#endif', ''])


def main(a):
    if a[:1] == ['defsyms'] and len(a) == 2:
        for n, v in zip(names(), values(int(a[1]))):
            print(f'--defsym={PREFIX}{n}=0x{v:08x}')
    elif a[:1] == ['pack'] and len(a) == 4:
        pack(*a[1:])
    elif a[:1] == ['fit'] and len(a) == 4:
        _, blob, rel = load(a[1])
        Path(a[3]).write_bytes(apply(blob, rel, values(int(a[2]))))
    elif a[:2] == ['header', '--check'] and len(a) == 3:
        if not Path(a[2]).exists() or Path(a[2]).read_text() != header():
            raise SystemExit(f'{a[2]} is not up to date: anyblob.py header {a[2]}')
    elif a[:1] == ['header'] and len(a) == 2:
        Path(a[1]).write_text(header())
    else:
        raise SystemExit(__doc__)


if __name__ == '__main__':
    main(sys.argv[1:])
