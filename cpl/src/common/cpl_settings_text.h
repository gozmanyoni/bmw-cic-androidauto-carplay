/* The text of settings.txt (cpl_settings.h): "key=value" lines. Only memory, no files: shared by CarPlay (cpl_settings.c)
 * and the install menu (com/instmenu). A line that is not one of ours stays where it is, so an older version keeps what a
 * newer one wrote. A key that is missing, or whose value is not one it can have, has its default. */
#ifndef CPL_SETTINGS_TEXT_H
#define CPL_SETTINGS_TEXT_H

#include "cpl_picture.h"

enum {
    CPL_SET_PICTURE,   /* picture: CPL_PIC_*, the picture mode */
    CPL_SET_DRIVE,     /* drive: the driver sits 0 left, 1 right */
    CPL_SET_GPS,       /* gps: 1 the iPhone may ask for the car's position, 0 it is not told that there is one */
    CPL_SET_CHARGE,    /* charge_ma: current offered to a wired iPhone; in no menu, for troubleshooting */
    CPL_SET_OFF_DELAY, /* offdelay_s: from the car switched off to CarPlay's disconnect */
    CPL_SET_POPUPS,    /* popups: 1 the CIC's own popups show over CarPlay */
    CPL_SET_KEYS
};
#define CPL_SET_FPS_KEY "fps"   /* before the picture modes: counts while there is no "picture" (cpl_picture_of_fps) */
#define CPL_SET_NAME_KEY "name" /* the car's name on the iPhone: 1..31 ASCII characters */
#define CPL_SET_NAME_DEFAULT "BMW"
#define CPL_SET_NAME_MAX 32     /* with its 0 */
#define CPL_SET_TEXT_MAX 4096   /* a longer file is not ours: read, never written */

struct cpls_def { const char *key; int def, min, max, step; };   /* between two steps: rounded down */
static const struct cpls_def kCplSetDefs[CPL_SET_KEYS] = {
    {"picture", CPL_PIC_DEFAULT, 0, CPL_PICS - 1, 1}, {"drive", 0, 0, 1, 1}, {"gps", 1, 0, 1, 1},
    {"charge_ma", 500, 0, 500, 1}, {"offdelay_s", 5, 0, 30, 5}, {"popups", 0, 0, 1, 1},
};

static inline int cpls_blank(char c) { return c == ' ' || c == '\t' || c == '\r'; }
static inline unsigned cpls_len(const char *s) { unsigned n = 0; while (s[n]) n++; return n; }

/* The first "key=" line at or after text: its start, *v and *n its value without the blanks around it, *next the line
 * after it; 0 if there is none. */
static inline const char *cpls_find(const char *text, const char *key, const char **v, unsigned *n, const char **next)
{
    const char *line = text;
    while (*line) {
        const char *p = line, *k = key, *e = line;
        while (*e && *e != '\n') e++;
        while (cpls_blank(*p)) p++;
        while (*k && *p == *k) { p++; k++; }
        while (cpls_blank(*p)) p++;
        if (!*k && *p == '=') {
            const char *a = p + 1, *b = e;
            while (a < b && cpls_blank(*a)) a++;
            while (b > a && cpls_blank(b[-1])) b--;
            *v = a; *n = (unsigned)(b - a); *next = *e ? e + 1 : e;
            return line;
        }
        line = *e ? e + 1 : e;
    }
    return 0;
}

/* The number in n characters (digits only), else -1. */
static inline int cpls_num(const char *s, unsigned n)
{
    int v = 0;
    unsigned i;
    if (!n || n > 6) return -1;
    for (i = 0; i < n; i++) {
        if (s[i] < '0' || s[i] > '9') return -1;
        v = v * 10 + (s[i] - '0');
    }
    return v;
}

/* And as the key can have it, else -1. */
static inline int cpls_check(int key, const char *s, unsigned n)
{
    const struct cpls_def *d = &kCplSetDefs[key];
    int v = cpls_num(s, n), r;
    if (v < d->min || v > d->max) return -1;
    for (r = v; r >= d->step; r -= d->step) {}   /* no division: SH4 libgcc */
    return v - r;
}

/* The picture mode for an earlier version's frame rate; -1: it is none (5 to 60). */
static inline int cpls_old_fps(const char *s, unsigned n)
{
    int v = cpls_num(s, n);
    return v < 5 || v > 60 ? -1 : cpl_picture_of_fps(v);
}

static inline int cpls_value(const char *text, int key)
{
    const char *v, *next;
    unsigned n;
    int r = cpls_find(text, kCplSetDefs[key].key, &v, &n, &next) ? cpls_check(key, v, n)
            : key == CPL_SET_PICTURE && cpls_find(text, CPL_SET_FPS_KEY, &v, &n, &next) ? cpls_old_fps(v, n) : -1;
    return r < 0 ? kCplSetDefs[key].def : r;
}

static inline int cpls_name_ok(const char *s, unsigned n)
{
    unsigned i;
    if (!n || n >= CPL_SET_NAME_MAX || s[0] == ' ' || s[n - 1] == ' ') return 0;
    for (i = 0; i < n; i++)
        if (s[i] < 0x20 || s[i] > 0x7e) return 0;
    return 1;
}

static inline void cpls_name(const char *text, char out[CPL_SET_NAME_MAX])
{
    const char *v, *next;
    unsigned n, i;
    if (!cpls_find(text, CPL_SET_NAME_KEY, &v, &n, &next) || !cpls_name_ok(v, n)) {
        v = CPL_SET_NAME_DEFAULT;
        n = cpls_len(v);
    }
    for (i = 0; i < n; i++) out[i] = v[i];
    out[n] = 0;
}

/* text with "key=value" in the place of its first line of that key (further ones go), or at its end; everything else as it
 * was. 0, or -1 if out (cap bytes) is too small. out is not text. */
static inline int cpls_put(const char *text, const char *key, const char *value, char *out, unsigned cap)
{
    unsigned o = 0, i;
    int put = 0;
    const char *at = text;
#define CPL_SET_C(c) do { if (o + 1 >= cap) return -1; out[o++] = (c); } while (0)
    for (;;) {
        const char *v, *next = 0, *line = cpls_find(at, key, &v, &i, &next);
        const char *end = line ? line : at + cpls_len(at);
        while (at < end) { CPL_SET_C(*at); at++; }
        if (line || !put) {
            if (!line && o && out[o - 1] != '\n') CPL_SET_C('\n');
            if (!put) {
                for (i = 0; key[i]; i++) CPL_SET_C(key[i]);
                CPL_SET_C('=');
                for (i = 0; value[i]; i++) CPL_SET_C(value[i]);
                CPL_SET_C('\n');
                put = 1;
            }
        }
        if (!line) break;
        at = next;
    }
#undef CPL_SET_C
    out[o] = 0;
    return 0;
}

static inline int cpls_put_int(const char *text, int key, int value, char *out, unsigned cap)
{
    char b[12];
    unsigned n = sizeof(b) - 1;
    if (value < kCplSetDefs[key].min || value > kCplSetDefs[key].max) return -1;
    b[n] = 0;
    do {   /* by subtraction, as above; the values have at most three digits */
        int q = 0, r = value;
        while (r >= 10) { r -= 10; q++; }
        b[--n] = (char)('0' + r);
        value = q;
    } while (value);
    return cpls_put(text, kCplSetDefs[key].key, b + n, out, cap);
}

#endif
