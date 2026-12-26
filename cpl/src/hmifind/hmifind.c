/* hmifind: is this CIC's HmiMain one CarPlay knows, and if not, can its addresses be found? (hmi_find.h)
 *   hmifind check HmiMain            0 listed, 3 not listed and found, 1 refused, 2 not readable
 *   hmifind write HmiMain out.bin    as check; writes out.bin (hmi_auto.h) only when it returns 3
 *   hmifind find HmiMain             the search alone, also on a listed build: compared with its table
 * HmiMain: a file, or "running" (QNX): the HmiMain that runs, read from its memory. On a CIC the file itself is gone once
 * HmiMain runs (/usr/Hmi/bin is not there any more), so the installer uses "running". Read only (/proc/PID/as, O_RDONLY),
 * and nothing in it is called. */
#ifdef __QNXNTO__
#define _LARGEFILE64_SOURCE 1
#include <devctl.h>
#include <dirent.h>
#include <sys/procfs.h>
/* Not in the toolchain's headers (13.5.0-2), though its libc.so.2 has it. */
extern off64_t lseek64(int, off64_t, int);
#endif
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "hmi_find.h"

static unsigned char *read_file(const char *path, long *len)
{
    FILE *h = fopen(path, "rb"); unsigned char *b = 0; long n;
    if (!h) return 0;
    if (!fseek(h, 0, SEEK_END) && (n = ftell(h)) > 0 && n < 64L << 20 && !fseek(h, 0, SEEK_SET) && (b = malloc(n))) {
        if (fread(b, 1, n, h) != (size_t)n) { free(b); b = 0; } else *len = n;
    }
    fclose(h);
    return b;
}
/* The file's image from the memory of the one HmiMain that runs: its ELF header is mapped at the link address, and each
 * segment's bytes go where the file has them. Words the start filled in (the GOT) or HmiMain has changed since differ
 * from the file; the search knows the two it looks at (hf.live). 0 = not read, why in errno. */
#ifdef __QNXNTO__
static int as_read(int h, u32 va, unsigned char *out, u32 len)
{
    if (lseek64(h, (off64_t)va, SEEK_SET) == (off64_t)-1) return 1;
    while (len) {
        int k = read(h, out, len > 65536 ? 65536 : len);
        if (k <= 0) return 1;
        out += k; len -= k;
    }
    return 0;
}
static int hmi_open(void)
{
    DIR *d = opendir("/proc"); struct dirent *e; int found = -1, n = 0;
    if (!d) return -1;
    while ((e = readdir(d)) != 0) {
        union { procfs_debuginfo i; char room[1104]; } u; char path[40]; const char *s; int pid = atoi(e->d_name), h;
        if (pid <= 1) continue;
        snprintf(path, sizeof path, "/proc/%d/as", pid);
        if ((h = open(path, O_RDONLY)) < 0) continue;
        memset(&u, 0, sizeof u);
        if (devctl(h, DCMD_PROC_MAPDEBUG_BASE, &u, sizeof u, 0) == EOK) {
            u.room[sizeof u - 1] = 0; s = strrchr(u.i.path, '/');
            if (!strcmp(s ? s + 1 : u.i.path, "HmiMain")) { if (!n++) { found = h; continue; } }
        }
        close(h);
    }
    closedir(d);
    if (n > 1) { close(found); found = -1; }
    if (n != 1) errno = ESRCH;
    return found;
}
static unsigned char *read_running(long *len)
{
    static unsigned char eh[4096]; unsigned char *b = 0; u32 ph, pn, i, max = 0; int h = hmi_open(), ok = 0;
    if (h < 0) return 0;
    if (!as_read(h, 0x08040000u, eh, sizeof eh) && !memcmp(eh, "\177ELF\1\1", 6) && eh[42] == 32) {
        ph = rd32(eh + 28); pn = eh[44] | eh[45] << 8; ok = pn <= 16 && ph <= sizeof eh - 32 * 16;
        for (i = 0; ok && i < pn; i++) {
            const unsigned char *p = eh + ph + 32 * i; u32 o = rd32(p + 4), fs = rd32(p + 16);
            if (rd32(p) != 1) continue;
            if (o > 32u << 20 || fs > 32u << 20) ok = 0; else if (o + fs > max) max = o + fs;
        }
        if (ok && max >= sizeof eh && (b = calloc(1, max)) != 0)
            for (i = 0; ok && i < pn; i++) {
                const unsigned char *p = eh + ph + 32 * i;
                if (rd32(p) == 1 && as_read(h, rd32(p + 8), b + rd32(p + 4), rd32(p + 16))) ok = 0;
            }
        else ok = 0;
    } else errno = ENOEXEC;
    close(h);
    if (!ok) { free(b); return 0; }
    *len = max;
    return b;
}
#endif
static int write_file(const char *path, const void *p, long n)
{
    int h = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644), ok;
    if (h < 0) return 1;
    ok = write(h, p, n) == n;                                /* no fsync: /tmp is RAM on a CIC and has none; the installer syncs its copy */
    if (close(h)) ok = 0;
    if (!ok) unlink(path);
    return !ok;
}
/* the search against the table made by hand: 0 the same (or a copy of the same code calling the same function) */
static int compare(struct hf *f, const IbaProfile *pr, const u32 *v)
{
    int i, bad = 0; unsigned k;
    if (pr->pxy_delta || pr->lm_slot_delta || pr->layout) { printf("DIFFERS: the build has another layout\n"); return 1; }
    for (i = 0; i < HA_NXLAT; i++) {
        unsigned long want = kHmiAutoRef[i];
        for (k = 0; k < pr->nxlat; k++) if (pr->xlat[k].from == kHmiAutoRef[i]) { want = pr->xlat[k].to; break; }
        if (want == v[i]) continue;
        if ((i == HA_ADDL || i == HA_ADDP || i == HA_DRAW) && !fn_read(f, (u32)want, &g_a) && !fn_read(f, v[i], &g_b) && hit(&g_hit[i], (u32)want) &&
            g_a.ncall == g_b.ncall && fn_call(&g_a, 0) == fn_call(&g_b, 0) && (i != HA_DRAW || fn_uses(f, &g_a, "_ZN9CHmiMedia8m_pIDrawE"))) {
            printf("SAME_CODE %d %#lx %#x\n", i, want, v[i]); continue;
        }
        printf("DIFFERS %d table %#lx found %#x\n", i, want, v[i]); bad = 1;
    }
    return bad;
}

int main(int argc, char **argv)
{
    static struct hf f; static u32 v[HA_N]; static struct HmiAuto r; const IbaProfile *pr; unsigned char *d; long n = 0; int i, find; char name[64];
    setvbuf(stdout, 0, _IOLBF, 0);
    if (argc < 3 || (strcmp(argv[1], "check") && strcmp(argv[1], "find") && strcmp(argv[1], "find-live") && (strcmp(argv[1], "write") || argc < 4))) {
        printf("usage: hmifind check HmiMain | write HmiMain out.bin | find HmiMain\n"); return 2;
    }
    find = argv[1][0] == 'f';                                /* find-live FILE: an image saved from a running one (tests) */
#ifdef __QNXNTO__
    if (!strcmp(argv[2], "running")) d = read_running(&n); else
#endif
    d = read_file(argv[2], &n);
    if (!d) { printf("HMI %s unreadable err=%d\n", argv[2], errno); return 2; }
    if (hf_open(&f, d, (u32)n)) { printf("HMI_REFUSED %s\n", f.why); return 1; }
    f.live = !strcmp(argv[2], "running") || !strcmp(argv[1], "find-live");
    hf_name(&f, name, sizeof name);
    printf("HMI %s\n", name);
    pr = hf_listed(&f);
    if (pr) printf("HMI_LISTED %s\n", pr->name);
    if (pr && !find) return 0;
    if (hf_find(&f, v)) { printf("HMI_REFUSED %s\n", f.why); return 1; }
    hf_result(&f, v, &r);
    if (find) for (i = 0; i < HA_N; i++) printf("ADDR %d %#010x\n", i, v[i]);
    if (find && pr && compare(&f, pr, v)) return 4;
    if (argv[1][0] == 'w' && write_file(argv[3], &r, sizeof r)) { printf("HMI_REFUSED cannot write %s err=%d\n", argv[3], errno); return 1; }
    printf("HMI_FOUND %d addresses, id %08x\n", HA_N, r.sym_fnv);
    return 3;
}
