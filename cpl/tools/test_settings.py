"""Compile the settings store (src/common/cpl_settings.c) and run it on a folder of the host."""
from pathlib import Path
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / "src"
code = r"""
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "cpl_settings.h"
static char dir[200];
static const char *at(const char *f) { static char p[300]; snprintf(p, sizeof p, "%s/%s", dir, f); return p; }
static void put(const char *f, const char *s) { FILE *h = fopen(at(f), "w"); assert(h); fputs(s, h); fclose(h); }
static int there(const char *f) { return access(at(f), F_OK) == 0; }
static int is(const char *s) {
    char b[8192]; FILE *h = fopen(at("settings.txt"), "r"); size_t n;
    if (!h) return 0;
    n = fread(b, 1, sizeof b - 1, h); b[n] = 0; fclose(h);
    if (strcmp(b, s)) printf("settings.txt: <%s>\n        want: <%s>\n", b, s);
    return !strcmp(b, s);
}
static void fresh(const char *root, const char *name) {
    snprintf(dir, sizeof dir, "%s/%s", root, name); assert(mkdir(dir, 0755) == 0); cpl_settings_dir(dir);
}
static void defaults(void) {
    char n[CPL_SET_NAME_MAX];
    assert(cpl_settings_get(CPL_SET_FPS) == 25 && cpl_settings_get(CPL_SET_DRIVE) == 0);
    assert(cpl_settings_get(CPL_SET_GPS) == 1 && cpl_settings_get(CPL_SET_CHARGE) == 500);
    assert(cpl_settings_get(CPL_SET_OFF_DELAY) == 5 && cpl_settings_get(CPL_SET_POPUPS) == 0);
    cpl_settings_name(n); assert(!strcmp(n, "BMW"));
}
int main(int argc, char **argv) {
    const char *root = argv[1]; char n[CPL_SET_NAME_MAX]; int i; (void)argc;

    fresh(root, "empty"); defaults(); assert(!there("settings.txt"));

    fresh(root, "parse");
    put("settings.txt", "# note\r\n fps = 30 \r\ndrive=1\ngps=0\ncharge_ma=0\nofdelay_s=9\nfuture=a b\nname= My Car \nfps=10");
    assert(cpl_settings_get(CPL_SET_FPS) == 30 && cpl_settings_get(CPL_SET_DRIVE) == 1);
    assert(cpl_settings_get(CPL_SET_GPS) == 0 && cpl_settings_get(CPL_SET_CHARGE) == 0);
    assert(cpl_settings_get(CPL_SET_OFF_DELAY) == 5);
    cpl_settings_name(n); assert(!strcmp(n, "My Car"));
    /* unknown lines stay, in their places; the key's second line goes */
    assert(cpl_settings_set(CPL_SET_FPS, 20) == 0);
    assert(is("# note\r\nfps=20\ndrive=1\ngps=0\ncharge_ma=0\nofdelay_s=9\nfuture=a b\nname= My Car \n"));
    assert(cpl_settings_set(CPL_SET_POPUPS, 1) == 0 && cpl_settings_get(CPL_SET_POPUPS) == 1);
    assert(cpl_settings_set_name("X1") == 0); cpl_settings_name(n); assert(!strcmp(n, "X1"));
    assert(cpl_settings_set_name("") != 0 && cpl_settings_set_name("\xc3\xa4") != 0);
    assert(cpl_settings_set(CPL_SET_DRIVE, 2) != 0 && cpl_settings_get(CPL_SET_DRIVE) == 1);

    /* a value it cannot have: the default; between two steps: rounded down */
    fresh(root, "bad");
    put("settings.txt", "fps=100\ndrive=2\ngps=yes\ncharge_ma=-1\noffdelay_s=35\npopups=\nname=\x01\n"); defaults();
    put("settings.txt", "fps=4\ndrive=1x\ngps=9999999999\ncharge_ma=501\noffdelay_s=\npopups=1 1\nname\n"); defaults();
    put("settings.txt", "fps=27\noffdelay_s=14\n");
    assert(cpl_settings_get(CPL_SET_FPS) == 25 && cpl_settings_get(CPL_SET_OFF_DELAY) == 10);

    /* the old files: taken over, then gone; a key already in settings.txt wins */
    fresh(root, "old");
    put("maxfps.txt", "30\n"); put("drive.txt", "1\n"); put("charge.txt", "200"); put("offdelay.txt", "20\r\n");
    put("popups.on", ""); put("name.txt", "E90\n"); put("settings.txt", "drive=0\n");
    assert(cpl_settings_get(CPL_SET_FPS) == 30);
    assert(is("drive=0\nfps=30\ncharge_ma=200\noffdelay_s=20\npopups=1\nname=E90\n"));
    for (i = 0; i < 6; i++) {
        static const char *f[] = {"maxfps.txt", "drive.txt", "charge.txt", "offdelay.txt", "popups.on", "name.txt"};
        assert(!there(f[i]));
    }
    assert(!there("settings.txt.new"));

    fresh(root, "oldbad"); put("maxfps.txt", "fast"); put("name.txt", "");
    defaults(); assert(!there("maxfps.txt") && !there("settings.txt"));

    /* the hard disk comes later */
    snprintf(dir, sizeof dir, "%s/late", root); cpl_settings_dir(dir);
    defaults(); assert(cpl_settings_set(CPL_SET_DRIVE, 1) != 0);
    assert(mkdir(dir, 0755) == 0); put("drive.txt", "1");
    assert(cpl_settings_get(CPL_SET_DRIVE) == 1 && !there("drive.txt"));

    /* not saved: the old value and the old files still count */
    fresh(root, "ro"); put("maxfps.txt", "15"); put("settings.txt", "drive=1\n");
    assert(chmod(dir, 0555) == 0);
    if (access(dir, W_OK) != 0) {
        assert(cpl_settings_get(CPL_SET_FPS) == 15 && there("maxfps.txt") && is("drive=1\n"));
        assert(cpl_settings_set(CPL_SET_DRIVE, 0) != 0 && cpl_settings_get(CPL_SET_DRIVE) == 1);
    } else puts("root: failed write by permissions not tested");
    assert(chmod(dir, 0755) == 0);
    fresh(root, "tmp"); put("settings.txt", "drive=1\n"); assert(mkdir(at("settings.txt.new"), 0755) == 0);
    assert(cpl_settings_set(CPL_SET_DRIVE, 0) != 0 && cpl_settings_get(CPL_SET_DRIVE) == 1);

    /* longer than ours may be: never written over */
    fresh(root, "big");
    { FILE *h = fopen(at("settings.txt"), "w"); for (i = 0; i < 6000; i++) fputc('#', h); fclose(h); }
    assert(cpl_settings_set(CPL_SET_DRIVE, 1) != 0); defaults();
    puts("ok"); return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    main = Path(tmp) / "main.c"
    main.write_text(code)
    exe = Path(tmp) / "test"
    subprocess.run(["cc", "-std=gnu99", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function", "-pthread",
                    f"-I{src / 'common'}", main, src / "common/cpl_settings.c", "-o", exe], check=True)
    root = Path(tmp) / "disk"
    root.mkdir()
    subprocess.run([exe, root], check=True)
