#!/usr/bin/env python3
"""Cut a blob into the pieces the simulator loads: prepare.py BLOB_DIR OUT_DIR. Runs in the c6x-gcc container.
BLOB_DIR: from ../build.sh."""
import os
import subprocess
import sys

src, out = sys.argv[1:]
os.makedirs(out, exist_ok=True)
syms = {}
for line in subprocess.check_output(['c6x-linux-gnu-nm', src + '/blob.elf'], text=True).splitlines():
    a, t, n = line.split()
    if t in 'tTA' or n.startswith(('blob', 'c64')):
        syms[n] = int(a, 16)
blob = open(src + '/blob.bin', 'rb').read()
org = syms['blob_header']
pieces = {'main': (org, org, 0x81af1a00 - org),
          'hot2': (syms['c64hot2_load'], syms['c64hot2_run'], syms['c64hot2_size']),
          'hot': (syms['c64hot_load'], syms['c64hot_run'], syms['c64hot_size']),
          'ipc': (0x81b00000, 0x81b00000, syms.get('blob_end', org + len(blob)) - 0x81b00000)}
for name, (load, run, size) in pieces.items():
    with open(f'{out}/{name}.bin', 'wb') as f:
        f.write(blob[load - org:load - org + size])
    with open(f'{out}/{name}.dis', 'w') as f:
        subprocess.check_call(['c6x-linux-gnu-objdump', '-D', '-z', '-EL', '-b', 'binary', '-m', 'tic6x', f'--adjust-vma={run:#x}',
                               f'{out}/{name}.bin'], stdout=f)
with open(out + '/blob.bin', 'wb') as f:
    f.write(blob)
with open(out + '/syms', 'w') as f:
    f.writelines(f'{a:08x} {n}\n' for n, a in sorted(syms.items(), key=lambda x: x[1]))
