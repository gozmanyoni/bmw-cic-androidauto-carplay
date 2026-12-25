"""Compile the settings store (src/common/cpl_settings.c) and run it on a folder of the host."""
from pathlib import Path
import subprocess
import sys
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
#include "cic/cpl_plan.h"
#include "cic/l1_quad.h"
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
    assert(cpl_settings_get(CPL_SET_PICTURE) == CPL_PIC_BALANCED && cpl_settings_get(CPL_SET_DRIVE) == 0);
    assert(cpl_settings_get(CPL_SET_GPS) == 1 && cpl_settings_get(CPL_SET_CHARGE) == 500);
    assert(cpl_settings_get(CPL_SET_OFF_DELAY) == 5 && cpl_settings_get(CPL_SET_POPUPS) == 0);
    cpl_settings_name(n); assert(!strcmp(n, "BMW"));
}
int main(int argc, char **argv) {
    const char *root = argv[1]; char n[CPL_SET_NAME_MAX]; int i; (void)argc;

    fresh(root, "empty"); defaults(); assert(!there("settings.txt"));

    fresh(root, "parse");
    put("settings.txt", "# note\r\n picture = 2 \r\ndrive=1\ngps=0\ncharge_ma=0\nofdelay_s=9\nfuture=a b\nname= My Car \npicture=0");
    assert(cpl_settings_get(CPL_SET_PICTURE) == CPL_PIC_SMOOTH && cpl_settings_get(CPL_SET_DRIVE) == 1);
    assert(cpl_settings_get(CPL_SET_GPS) == 0 && cpl_settings_get(CPL_SET_CHARGE) == 0);
    assert(cpl_settings_get(CPL_SET_OFF_DELAY) == 5);
    cpl_settings_name(n); assert(!strcmp(n, "My Car"));
    /* unknown lines stay, in their places; the key's second line goes */
    assert(cpl_settings_set(CPL_SET_PICTURE, CPL_PIC_SHARP) == 0);
    assert(is("# note\r\npicture=0\ndrive=1\ngps=0\ncharge_ma=0\nofdelay_s=9\nfuture=a b\nname= My Car \n"));
    assert(cpl_settings_set(CPL_SET_POPUPS, 1) == 0 && cpl_settings_get(CPL_SET_POPUPS) == 1);
    assert(cpl_settings_set_name("X1") == 0); cpl_settings_name(n); assert(!strcmp(n, "X1"));
    assert(cpl_settings_set_name("") != 0 && cpl_settings_set_name("\xc3\xa4") != 0);
    assert(cpl_settings_set(CPL_SET_DRIVE, 2) != 0 && cpl_settings_get(CPL_SET_DRIVE) == 1);

    /* a value it cannot have: the default; between two steps: rounded down */
    fresh(root, "bad");
    put("settings.txt", "picture=3\ndrive=2\ngps=yes\ncharge_ma=-1\noffdelay_s=35\npopups=\nname=\x01\n"); defaults();
    put("settings.txt", "picture=-1\ndrive=1x\ngps=9999999999\ncharge_ma=501\noffdelay_s=\npopups=1 1\nname\n"); defaults();
    put("settings.txt", "offdelay_s=14\n");
    assert(cpl_settings_get(CPL_SET_OFF_DELAY) == 10);

    /* the old files: taken over, then gone; a key already in settings.txt wins */
    fresh(root, "old");
    put("maxfps.txt", "50\n"); put("drive.txt", "1\n"); put("charge.txt", "200"); put("offdelay.txt", "20\r\n");
    put("popups.on", ""); put("name.txt", "E90\n"); put("settings.txt", "drive=0\n");
    assert(cpl_settings_get(CPL_SET_PICTURE) == CPL_PIC_SMOOTH);
    assert(is("drive=0\npicture=2\ncharge_ma=200\noffdelay_s=20\npopups=1\nname=E90\n"));
    for (i = 0; i < 6; i++) {
        static const char *f[] = {"maxfps.txt", "drive.txt", "charge.txt", "offdelay.txt", "popups.on", "name.txt"};
        assert(!there(f[i]));
    }
    assert(!there("settings.txt.new"));

    fresh(root, "oldbad"); put("maxfps.txt", "fast"); put("name.txt", "");
    defaults(); assert(!there("maxfps.txt") && !there("settings.txt"));

    /* the picture mode: whatever is no mode is the default; an old frame rate counts until there is a mode */
    fresh(root, "picture");
    { static const char *bad[] = {"", "1x", "sharp", "9", "99999999", "0 1", "\x01"}; char t[64];
      for (i = 0; i < 7; i++) { snprintf(t, sizeof t, "picture=%s\nfps=10\n", bad[i]); put("settings.txt", t); defaults(); }
      for (i = 0; i <= 65; i++) {
          int want = i < 5 || i > 60 ? CPL_PIC_DEFAULT : i < 25 ? CPL_PIC_SHARP : i <= 30 ? CPL_PIC_DEFAULT : CPL_PIC_SMOOTH;
          snprintf(t, sizeof t, "fps=%d\n", i); put("settings.txt", t); assert(cpl_settings_get(CPL_SET_PICTURE) == want);
          unlink(at("settings.txt")); snprintf(t, sizeof t, "%d\n", i); put("maxfps.txt", t); cpl_settings_dir(dir);
          assert(cpl_settings_get(CPL_SET_PICTURE) == want && !there("maxfps.txt")); unlink(at("settings.txt"));
      } }
    put("settings.txt", "fps=50\n"); put("maxfps.txt", "10"); cpl_settings_dir(dir); assert(cpl_settings_get(CPL_SET_PICTURE) == CPL_PIC_SMOOTH && !there("maxfps.txt"));
    assert(cpl_settings_set(CPL_SET_PICTURE, CPL_PIC_SHARP) == 0 && cpl_settings_get(CPL_SET_PICTURE) == CPL_PIC_SHARP && is("fps=50\npicture=0\n"));
    assert(cpl_settings_set(CPL_SET_PICTURE, 3) != 0 && cpl_settings_set(CPL_SET_PICTURE, -1) != 0);

    /* what the test car has: the shipped 25 is no choice */
    fresh(root, "car"); put("maxfps.txt", "25\n"); put("drive.txt", "1\n"); put("name.txt", "BMW\n"); put("buttons.txt", "x"); put("res.txt", "800x320@30\n");
    assert(cpl_settings_get(CPL_SET_PICTURE) == CPL_PIC_BALANCED && is("picture=1\ndrive=1\nname=BMW\n") && there("buttons.txt") && !there("maxfps.txt"));

    /* the plan: taken when a session starts, from any mode to any other; a change during it is the next one's */
    fresh(root, "plan"); assert(cpl_plan() == cpl_plan() && !strcmp(cpl_plan()->name, "sharp"));
    { int a, b;
      for (a = 0; a < CPL_PICS; a++) for (b = 0; b < CPL_PICS; b++) {
          const struct cpl_picture *p;
          assert(cpl_settings_set(CPL_SET_PICTURE, a) == 0); cpl_plan_take(); p = cpl_plan();
          assert(p->w == kCplPicture[a].w);
          assert(cpl_settings_set(CPL_SET_PICTURE, b) == 0);
          assert(cpl_plan() == p && p->h == kCplPicture[a].h && p->stretch == kCplPicture[a].stretch);
          cpl_plan_take(); assert(!strcmp(cpl_plan()->name, kCplPicture[b].name));
      }
      for (a = 0; a < CPL_PICS; a++) {
          const struct cpl_picture *p = &kCplPicture[a];
          assert(p->fps % 5 == 0 && p->w % 16 == 0 && p->h % 2 == 0 && p->w <= 1280 && p->h <= 480);
          assert(p->stretch == (p->w < 1280) && p->tvofree == (p->fps > 25) && (!p->stretch || l1_quad_width((unsigned)p->h) == (unsigned)p->w));
      } }

    /* another DSP image, or none: no tvofree, and 25 pictures at most */
    { static const long stock[] = {0, 2356132, 2362340, 2362232, 2026684, 2363004, 2363004}; int a, b;
      for (b = 0; b < 7; b++) {
          unlink(CPL_DSP_IMG);
          if (stock[b]) {          /* as dspload writes it; the last one without the decoder */
              FILE *h = fopen(CPL_DSP_IMG, "w"); static const unsigned char rec[] = {0, 1, 0, 0, 0x81, 0x9f, 0x70, 0xe0, 'B', 'C', 'V', 'A'};
              assert(h); fseek(h, stock[b] - 4, SEEK_SET); fwrite(b == 6 ? "\0\0\0\0" : (const char *)rec, 1, b == 6 ? 4 : 12, h);
              if (b != 6) { fseek(h, stock[b] + 4 + 65536, SEEK_SET); fwrite("\0\0\0\0", 1, 4, h); }
              fclose(h);
          }
          for (a = 0; a < CPL_PICS; a++) {
              const struct cpl_picture *p, *k = &kCplPicture[a];
              assert(cpl_settings_set(CPL_SET_PICTURE, a) == 0); cpl_plan_take(); p = cpl_plan();
              assert(p->w == k->w && p->h == k->h && p->stretch == k->stretch && !strcmp(p->name, k->name));
              if (b == 5 || !k->tvofree) assert(p->fps == k->fps && p->tvofree == k->tvofree); else assert(p->fps == 25 && !p->tvofree);
          }
      } }

    /* the hard disk comes later */
    snprintf(dir, sizeof dir, "%s/late", root); cpl_settings_dir(dir);
    defaults(); assert(cpl_settings_set(CPL_SET_DRIVE, 1) != 0);
    assert(mkdir(dir, 0755) == 0); put("drive.txt", "1");
    assert(cpl_settings_get(CPL_SET_DRIVE) == 1 && !there("drive.txt"));

    /* not saved: the old value and the old files still count */
    fresh(root, "ro"); put("maxfps.txt", "15"); put("settings.txt", "drive=1\n");
    assert(chmod(dir, 0555) == 0);
    if (access(dir, W_OK) != 0) {
        assert(cpl_settings_get(CPL_SET_PICTURE) == CPL_PIC_SHARP && there("maxfps.txt") && is("drive=1\n"));
        assert(cpl_settings_set(CPL_SET_DRIVE, 0) != 0 && cpl_settings_get(CPL_SET_DRIVE) == 1);
    } else puts("root: failed write by permissions not tested");
    assert(chmod(dir, 0755) == 0);
    fresh(root, "tmp"); put("settings.txt", "drive=1\n"); assert(mkdir(at("settings.txt.new"), 0755) == 0);
    assert(cpl_settings_set(CPL_SET_DRIVE, 0) != 0 && cpl_settings_get(CPL_SET_DRIVE) == 1);

    /* damaged, longer than ours may be or with NUL bytes: the defaults, and the next change replaces it */
    { static const int len[] = {4093, 4094, 4095, 4096, 6000, 3}; int k;
      fresh(root, "big");
      for (k = 0; k < 6; k++) {
          FILE *h = fopen(at("settings.txt"), "w"); fputs("drive=1\n", h);
          for (i = 8; i < len[k]; i++) fputc('#', h);
          if (len[k] == 3) fwrite("\0\0gps=0\n", 1, 8, h);
          fclose(h);
          if (len[k] < 4095 && k < 5) { assert(cpl_settings_get(CPL_SET_DRIVE) == 1); continue; }
          defaults(); assert(cpl_settings_set(CPL_SET_GPS, 0) == 0 && is("gps=0\n") && cpl_settings_get(CPL_SET_GPS) == 0);
      }
      /* never written so long that it would be damaged */
      { FILE *h = fopen(at("settings.txt"), "w"); for (i = 0; i < 4093; i++) fputc('#', h); fputc('\n', h); fclose(h); }
      assert(cpl_settings_set(CPL_SET_DRIVE, 1) != 0 && cpl_settings_get(CPL_SET_DRIVE) == 0); }
    /* not readable, a real error: not written over */
    fresh(root, "error"); assert(mkdir(at("settings.txt"), 0755) == 0);
    defaults(); assert(cpl_settings_set(CPL_SET_DRIVE, 1) != 0);
    puts("ok"); return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    main = Path(tmp) / "main.c"
    main.write_text(code)
    exe = Path(tmp) / "test"
    dsp = Path(tmp) / "dsp.bin"
    subprocess.run(["cc", f'-DCPL_DSP_IMG="{dsp}"', "-std=gnu99", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function", "-pthread",
                    # gcc only: it does not see that the values are small enough for their buffer
                    *(["-Wno-format-truncation"] if sys.platform == "linux" else []),
                    f"-I{src}", f"-I{src / 'common'}", main, src / "common/cpl_settings.c",
                    src / "cic/cpl_plan.c", "-o", exe], check=True)
    root = Path(tmp) / "disk"
    root.mkdir()
    subprocess.run([exe, root], check=True)
