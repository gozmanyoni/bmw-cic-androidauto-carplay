#!/usr/bin/env python3
"""Unpack the QNX Momentics 6.3.0 SP3 SH4 cross toolchain from its Linux-host ISO, without its installer.

The ISO's installer (qnx_linux_setup.jar, InstallShield MultiPlatform, 2006) needs a Java of its time and an
x86 Linux desktop. The build needs none of what it does beyond copying files: build.py uses only the GNU
ntosh-* tools, no qcc and no license check. This script reads the installer's payload directly:

  * the jar keeps every file once, zlib-compressed, as <resource id>/md5/<md5 of the uncompressed file>;
  * <resource id>/index (zlib chunks) lists each path, preceded by that md5 and followed by its size and
    mode bits (0x1000 directory, 0x0100 executable).

It extracts host/linux/x86 and the SH4 (shle) target files of the SP3 jar, lays the 6.3.2 Core OS update
(NTOCoreOS632/ntocore-*.bin, the same format behind a launcher) over them as the installer would, and adds
what the installer itself creates: the ntosh-* tool names and the libX.so links for -lX.

The host tools are 32-bit x86 Linux programs: run them with tools/qnx630/build.sh (Docker, linux/386).

Usage:  python3 tools/qnx630/extract_qnx630.py ISO_OR_MOUNTED_DIR [--out DIR]     (DIR defaults to ~/qnx630)
        On macOS an .iso is attached read-only with hdiutil and detached afterwards. On Linux, mount it first
        (sudo mount -o loop,ro qnx...iso /mnt) and pass the mount point.
"""
import argparse
import hashlib
import os
import re
import struct
import subprocess
import sys
import tempfile
import zipfile
import zlib
from pathlib import Path

WANT = ('host/linux/x86/', 'target/qnx6/shle/', 'target/qnx6/usr/include/', 'target/qnx6/etc/')
MODE_DIR, MODE_EXEC = 0x1000, 0x0100
SH = 'sh-unknown-nto-qnx6.3.0'
# Installer-made names: build.py calls ntosh-*; binutils for ar/strip/objcopy/nm are the multi-target ones.
TOOL_LINKS = {
    'ntosh-gcc-3.3.5': f'{SH}-gcc', 'ntosh-gcc': f'{SH}-gcc',
    'ntosh-g++-3.3.5': f'{SH}-g++', 'ntosh-g++': f'{SH}-g++',
    'ntosh-as': f'{SH}-as', 'ntosh-ld': f'{SH}-ld',
    'ntosh-ar': 'ntomulti-ar', 'ntosh-strip': 'ntomulti-strip',
    'ntosh-objcopy': 'ntomulti-objcopy', 'ntosh-nm': 'ntomulti-nm',
}
ENTRY = re.compile(rb'([\x00-\x02][\x01-\xff])((?:host|target)/[\x20-\x7e]+?)\x00\x00\x00[\x00-\x09]')


def read_index(raw):
    """The index is a run of zlib streams (each behind a small header): their concatenation."""
    out, p = bytearray(), 0
    while True:
        i = raw.find(b'\x78\x9c', p)
        if i < 0:
            return bytes(out)
        d = zlib.decompressobj()
        out += d.decompress(raw[i:])
        p = len(raw) - len(d.unused_data)


def entries(index):
    for m in ENTRY.finditer(index):
        path = m.group(2)
        if struct.unpack('>H', m.group(1))[0] != len(path):
            continue
        s, e = m.start(), m.end()
        size = struct.unpack('>Q', index[e:e + 8])[0]
        mode = struct.unpack('>H', index[e + 20:e + 22])[0]
        yield path.decode(), index[s - 16:s].hex(), size, mode


def extract_jar(jar, out):
    res = next(n.split('/')[0] for n in jar.namelist() if n.endswith('/index') and n.count('/') == 1)
    index = read_index(jar.read(f'{res}/index'))
    n = 0
    for path, md5, size, mode in entries(index):
        if not path.startswith(WANT):
            continue
        dst = out / path
        if mode & MODE_DIR:
            dst.mkdir(parents=True, exist_ok=True)
            continue
        dst.parent.mkdir(parents=True, exist_ok=True)
        data = zlib.decompress(jar.read(f'{res}/md5/{md5}')) if size else b''
        if len(data) != size or (size and hashlib.md5(data).hexdigest() != md5):
            raise SystemExit(f'{path}: payload does not match the index (size {len(data)} != {size} or md5)')
        if dst.is_symlink():
            dst.unlink()
        dst.write_bytes(data)
        dst.chmod(0o755 if mode & MODE_EXEC else 0o644)
        n += 1
    return n


def add_links(out):
    bin_dir = out / 'host/linux/x86/usr/bin'
    for name, target in TOOL_LINKS.items():
        if not (bin_dir / target).exists():
            raise SystemExit(f'{target} not in {bin_dir}: not the 6.3.0 SP3 Linux-host ISO?')
        link = bin_dir / name
        if link.is_symlink() or link.exists():
            link.unlink()
        link.symlink_to(target)
    n = 0
    for d in (out / 'target/qnx6/shle/lib', out / 'target/qnx6/shle/usr/lib'):
        for f in sorted(d.glob('lib*.so.[0-9]*')):
            dev = d / (f.name.split('.so.')[0] + '.so')
            if not dev.exists() and not dev.is_symlink():
                dev.symlink_to(f.name)
                n += 1
    return n


def run(media, out):
    setup = media / 'qnx_linux_setup.jar'
    if not setup.exists():
        raise SystemExit(f'{setup} not found: pass the QNX Momentics 6.3.0 SP3 Linux-host ISO')
    with zipfile.ZipFile(setup) as jar:
        print(f'6.3.0 SP3: {extract_jar(jar, out)} files')
    core = sorted((media / 'NTOCoreOS632').glob('ntocore-*-linux.bin'))
    if core:
        with zipfile.ZipFile(core[0]) as jar:   # a launcher with the jar appended: zipfile skips the prefix
            print(f'6.3.2 Core OS ({core[0].name}): {extract_jar(jar, out)} files')
    else:
        print('no NTOCoreOS632/ntocore-*-linux.bin on this media: 6.3.0 SP3 target files only')
    print(f'library links: {add_links(out)}')


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('media', type=Path, help='the .iso, or the directory it is mounted on')
    ap.add_argument('--out', type=Path, default=Path.home() / 'qnx630')
    a = ap.parse_args()
    out = a.out.expanduser().resolve()
    out.mkdir(parents=True, exist_ok=True)
    if a.media.is_dir():
        run(a.media, out)
    elif sys.platform == 'darwin':
        with tempfile.TemporaryDirectory() as mnt:
            subprocess.run(['hdiutil', 'attach', '-readonly', '-nobrowse', '-mountpoint', mnt, str(a.media)],
                           check=True, stdout=subprocess.DEVNULL)
            try:
                run(Path(mnt), out)
            finally:
                subprocess.run(['hdiutil', 'detach', '-force', mnt], stdout=subprocess.DEVNULL)
    else:
        raise SystemExit('mount the ISO first (sudo mount -o loop,ro FILE.iso /mnt) and pass the mount point')
    print(f'done: QNX_HOST={out}/host/linux/x86 QNX_TARGET={out}/target/qnx6')


if __name__ == '__main__':
    main()
