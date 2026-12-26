#!/usr/bin/env python3
"""The loop guard on the PC: when CPPlugin starts and when it stays off (cpl_guard.h), that cpl_create asks it before anything
else, and that a finished install takes it back (cpl_guard_reset)."""
import re
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PLUGIN = ROOT / 'src/plugin'
CPP = r'''
#undef NDEBUG
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define CPL_GUARD_RUN "start.run"
#define CPL_GUARD_RUN_NEW "start.run.new"
#define CPL_GUARD_OFF "start.off"
''' + ''.join(re.findall(r'#define CPL_GUARD_(?:OK_S|CRASHES|CUTS) .*\n', (ROOT / 'src/cic/cpl_paths.h').read_text())) + r'''
static unsigned core[3]; static void auto_core_id(unsigned* id) { memcpy(id, core, sizeof core); }
#include "cpl_guard.h"
static CplGuard g;
static int there(const char* p) { return access(p, 0) == 0; }
static void clean() { unlink(CPL_GUARD_RUN); unlink(CPL_GUARD_OFF); memset(core, 0, sizeof core); }
static void crash() { core[0]++; core[2]++; }
int main() {
    assert(CPL_GUARD_CRASHES == 2 && CPL_GUARD_CUTS == 5);
    /* good starts: never off, nothing left */
    for (int i = 0; i < 50; ++i) { assert(guard_begin(&g) && there(CPL_GUARD_RUN) && !g.crashes && !g.cut); guard_done(); assert(!there(CPL_GUARD_RUN)); }
    /* crash after crash: the third start is off, and stays off */
    assert(guard_begin(&g)); crash(); assert(guard_begin(&g) && g.crashes == 1); crash();
    for (int i = 0; i < 5; ++i) { assert(!guard_begin(&g) && there(CPL_GUARD_OFF)); }
    clean();
    /* a dump from before the first start is no crash; two crashes with a good start between are not in a row */
    crash(); assert(guard_begin(&g)); guard_done(); assert(guard_begin(&g) && !g.crashes);
    crash(); assert(guard_begin(&g) && g.crashes == 1); guard_done();
    crash(); assert(guard_begin(&g) && g.crashes == 0); crash(); assert(guard_begin(&g) && g.crashes == 1);
    clean();
    /* no dump: four cut short are allowed, the fifth switches off */
    for (int i = 0; i < 5; ++i) assert(guard_begin(&g) && g.cut == (unsigned)i);
    assert(!guard_begin(&g) && g.cut == 5 && there(CPL_GUARD_OFF));
    clean();
    /* a mark that cannot be read counts as cut short, not as off */
    { int f = open(CPL_GUARD_RUN, O_WRONLY | O_CREAT, 0644); assert(write(f, "x", 1) == 1); close(f); }
    assert(guard_begin(&g) && g.cut == 1 && !g.crashes);
    clean();
    /* CPL_GUARD_OFF cannot be made: off all the same, at every start */
    assert(guard_begin(&g)); crash(); assert(guard_begin(&g)); crash();
    assert(chmod(".", 0555) == 0);
    int root = access(".", 2) == 0;
    if (!root) for (int i = 0; i < 3; ++i) assert(!guard_begin(&g) && !there(CPL_GUARD_OFF));
    assert(chmod(".", 0755) == 0);
    clean();
    /* no directory to write to (the HDD is not there): CarPlay starts */
    assert(mkdir("ro", 0555) == 0 && chdir("ro") == 0);
    if (!root) for (int i = 0; i < 9; ++i) assert(guard_begin(&g) && !there(CPL_GUARD_RUN));
    puts("guard ok");
    return 0;
}
'''

with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    (tmp / 't.cpp').write_text(CPP)
    subprocess.run(['c++', '-std=c++11', '-Wall', '-Wextra', '-Werror', f'-I{PLUGIN}', tmp / 't.cpp', '-o', tmp / 't'], check=True)
    run = tmp / 'run'
    run.mkdir()
    subprocess.run([tmp / 't'], cwd=run, check=True)

    # the installer's reset: the counting mark goes silently, off asks for the restart
    src = (ROOT / 'installer/cpl_install.sh').read_text()
    fn = src[src.index('cpl_guard_reset() {'):src.index('\ncpl_install() {')]
    car = tmp / 'car'
    car.mkdir()

    def reset():
        return subprocess.run(['sh', '-c', fn + '\nCHANGED=0\ncpl_guard_reset\necho "CHANGED $CHANGED"'], check=True,
                              env={'PATH': '/bin:/usr/bin', 'CDIR': str(car)}, capture_output=True, text=True).stdout
    assert reset() == 'CHANGED 0\n'
    (car / 'start.run').write_text('x')
    assert reset() == 'CHANGED 0\n' and not list(car.iterdir())
    (car / 'start.off').write_text('x')
    out = reset()
    assert 'GUARD_RESET (' in out and out.endswith('CHANGED 1\n') and not list(car.iterdir())
    body = src[src.index('\ncpl_install() {'):]
    assert body.index('echo CPL_PLUGIN_SAME') < body.index('    cpl_guard_reset\n') < body.index('    return 0\n}\n', body.index('echo CPL_PLUGIN_SAME'))

# cpl_create: the guard comes first, and off means nothing is made
cpp = (PLUGIN / 'CPPlugin.cpp').read_text()
create = cpp[cpp.index('extern "C" void* cpl_create('):cpp.index('extern "C" void cpl_destroy(')]
assert create.index('guard_begin(') < create.index('mkdir(') < create.index('return 0; }\n') < create.index('new bmw::PluginApp(')
print('ok')
