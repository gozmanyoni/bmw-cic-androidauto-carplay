#include "cpl_settings.h"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "../cic/cpl_paths.h"

#define SET_FILE "settings.txt"
#define SET_NEW_MAX (CPL_SET_TEXT_MAX - 1)  /* one less than read_text takes */

static pthread_mutex_t g_mx = PTHREAD_MUTEX_INITIALIZER;   /* all below */
static const char *g_dir = CPL_DIR;
static int g_no_legacy;                    /* the old files are gone: not looked for any more */
static char g_text[CPL_SET_TEXT_MAX], g_new[CPL_SET_TEXT_MAX], g_back[CPL_SET_TEXT_MAX];

/* The old files; popups.on had no text: there was on. */
static const struct { const char *file; int key; } kLegacy[] = {
    {"maxfps.txt", CPL_SET_PICTURE},      {"drive.txt", CPL_SET_DRIVE},   {"charge.txt", CPL_SET_CHARGE},
    {"offdelay.txt", CPL_SET_OFF_DELAY},  {"popups.on", CPL_SET_POPUPS},  {"name.txt", CPL_SET_KEYS},
};
#define LEGACY_N ((int)(sizeof(kLegacy) / sizeof(kLegacy[0])))

static void path_of(char *out, size_t cap, const char *file, const char *end)
{
    snprintf(out, cap, "%s/%s%s", g_dir, file, end);
}

/* The file's text: its length, -1 not there, -2 not readable, -3 damaged: a NUL in it, or cap - 1 bytes and more. */
static int read_text(const char *file, char *out, size_t cap)
{
    char path[160];
    size_t n = 0;
    int fd, r;
    out[0] = 0;
    path_of(path, sizeof(path), file, "");
    if ((fd = open(path, O_RDONLY)) < 0)
        return errno == ENOENT ? -1 : -2;
    while (n < cap - 1 && (r = (int)read(fd, out + n, cap - 1 - n)) != 0) {
        if (r < 0) {
            if (errno == EINTR)
                continue;
            close(fd);
            out[0] = 0;
            return -2;
        }
        n += (size_t)r;
    }
    close(fd);
    out[n] = 0;
    return n < cap - 1 && strlen(out) == n ? (int)n : -3;
}

/* Beside the old one first: a power cut leaves one or the other. 0 once it has been read back. */
static int write_text(const char *text)
{
    char tmp[160], path[160];
    size_t len = strlen(text), n = 0;
    int fd, ok = 1;
    path_of(tmp, sizeof(tmp), SET_FILE, ".new");
    path_of(path, sizeof(path), SET_FILE, "");
    if ((fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644)) < 0)
        return -1;
    while (ok && n < len) {
        int w = (int)write(fd, text + n, len - n);
        if (w > 0)
            n += (size_t)w;
        else if (w == 0 || errno != EINTR)
            ok = 0;
    }
    ok = ok && fsync(fd) == 0;
    ok = close(fd) == 0 && ok;
    if (!ok || rename(tmp, path) != 0) {
        unlink(tmp);
        return -1;
    }
    return read_text(SET_FILE, g_back, sizeof(g_back)) == (int)len && strcmp(g_back, text) == 0 ? 0 : -1;
}

/* An old file's setting goes into g_text, unless its key is there already. 1: g_text changed. */
static int take_legacy(int i, char *text)
{
    const char *key = kLegacy[i].key == CPL_SET_KEYS ? CPL_SET_NAME_KEY : kCplSetDefs[kLegacy[i].key].key;
    const char *v, *next;
    char value[8];
    unsigned n = 0, a = 0;
    if (cpls_find(g_text, key, &v, &n, &next) ||
        (kLegacy[i].key == CPL_SET_PICTURE && cpls_find(g_text, CPL_SET_FPS_KEY, &v, &n, &next)))
        return 0;
    if (kLegacy[i].key == CPL_SET_KEYS)             /* the first line */
        text[strcspn(text, "\n")] = 0;
    n = (unsigned)strlen(text);
    while (a < n && (cpls_blank(text[a]) || text[a] == '\n'))
        a++;
    while (n > a && (cpls_blank(text[n - 1]) || text[n - 1] == '\n'))
        text[--n] = 0;
    text += a;
    n -= a;
    if (kLegacy[i].key == CPL_SET_KEYS) {
        if (!cpls_name_ok(text, n))
            return 0;
    } else {
        int num = kLegacy[i].key == CPL_SET_POPUPS ? 1 :
                  kLegacy[i].key == CPL_SET_PICTURE ? cpls_old_fps(text, n) : cpls_check(kLegacy[i].key, text, n);
        if (num < 0)
            return 0;                               /* what it held never counted: the default */
        snprintf(value, sizeof(value), "%d", num);
        text = value;
    }
    if (cpls_put(g_text, key, text, g_new, SET_NEW_MAX) != 0)
        return 0;
    memcpy(g_text, g_new, sizeof(g_text));
    return 1;
}

/* g_text as the disk has it, the old files' settings with it; nothing of a damaged one, which the next write replaces. 0, or
 * -1: it could not be read, and must not be written over. */
static int load(void)
{
    char text[160], path[160];
    int seen[LEGACY_N], any = 0, changed = 0, i, left = 0;
    int rc = read_text(SET_FILE, g_text, sizeof(g_text));
    if (rc == -2)
        return -1;
    if (rc == -3)
        g_text[0] = 0;
    if (g_no_legacy)
        return 0;
    for (i = 0; i < LEGACY_N; i++) {
        int n = read_text(kLegacy[i].file, text, sizeof(text));
        seen[i] = n != -1;
        if (n < -1)
            text[0] = 0;
        any |= seen[i];
        if (seen[i])
            changed |= take_legacy(i, text);
    }
    if (!any) {
        g_no_legacy = access(g_dir, F_OK) == 0;     /* not before the hard disk is there */
        return 0;
    }
    if (changed && write_text(g_text) != 0)
        return 0;                                   /* the old files stay and count; tried again at the next read */
    for (i = 0; i < LEGACY_N; i++) {
        path_of(path, sizeof(path), kLegacy[i].file, "");
        if (seen[i] && unlink(path) != 0 && errno != ENOENT)
            left = 1;
    }
    g_no_legacy = !left;
    return 0;
}

int cpl_settings_get(int key)
{
    int v;
    pthread_mutex_lock(&g_mx);
    (void)load();
    v = cpls_value(g_text, key);
    pthread_mutex_unlock(&g_mx);
    return v;
}

void cpl_settings_name(char out[CPL_SET_NAME_MAX])
{
    pthread_mutex_lock(&g_mx);
    (void)load();
    cpls_name(g_text, out);
    pthread_mutex_unlock(&g_mx);
}

int cpl_settings_set(int key, int value)
{
    int rc;
    pthread_mutex_lock(&g_mx);
    rc = load() == 0 && cpls_put_int(g_text, key, value, g_new, SET_NEW_MAX) == 0 ? write_text(g_new) : -1;
    pthread_mutex_unlock(&g_mx);
    return rc;
}

int cpl_settings_set_name(const char *name)
{
    int rc;
    pthread_mutex_lock(&g_mx);
    rc = cpls_name_ok(name, (unsigned)strlen(name)) && load() == 0 &&
         cpls_put(g_text, CPL_SET_NAME_KEY, name, g_new, SET_NEW_MAX) == 0 ? write_text(g_new) : -1;
    pthread_mutex_unlock(&g_mx);
    return rc;
}

void cpl_settings_dir(const char *dir)
{
    pthread_mutex_lock(&g_mx);
    g_dir = dir;
    g_no_legacy = 0;
    pthread_mutex_unlock(&g_mx);
}
