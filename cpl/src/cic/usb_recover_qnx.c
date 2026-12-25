/* Recovering the CIC's USB stack when it hangs: see usb_recover_qnx.h.
 *
 * In the hang no transfer completes while io-usb's threads are all idle and the EHCI controller runs without an
 * error: io-usb waits for completions that never come.
 *
 * First, within the session, the controller alone (cp_ehci_fast_unwedge). For the rest of this the session has ended.
 *
 * Then the port's power, off and on (cp_ehci_port_cycle): io-usb's port thread polls the ports every 100 ms and
 * takes a connect change as an unplug and a replug. usbd_reset_device() would be no more than that and waits for
 * io-usb. If that does not help, once more for longer. Only starting io-usb resets the whole controller
 * (devu-ehci.so's EHCI_GResetHC, called by ehci_controller_init), so that comes last.
 *
 * No SIGTERM for io-usb: its handler unmaps the controllers' registers while the port thread goes on polling them.
 * That thread faults (SIGSEGV on the OHCI port status) and the process lingers for seconds. It gets SIGKILL.
 *
 * Nobody restarts io-usb when it exits (starter.cfg: MaxProcessRestarts 0, OnTerminate IGNORE_ALL). Its CIC
 * clients are vdev-medialaunch (USB sticks), devb-umass and CicHighEceUsaSecond, not HmiMain. Whether
 * vdev-medialaunch reconnects to a restarted io-usb is unknown (a USB stick may need a CIC restart to be seen).
 *
 * On some CICs /sbin/io-usb cannot be opened any more once the CIC runs, though the starter ran it from there: spawn
 * says ENOENT, and USB, the CIC's own included, stays dead until the CIC restarts. So io-usb is ended only when its
 * program, its host controller DLLs and its command line were found first (iousb_check).
 *
 * A killed io-usb leaves the controllers running and DMA-writing into freed memory (OHCI updates the frame number
 * every ms). Hence disabling their interrupts and bus mastering before SIGKILL and resetting them after it. */
#include "usb_recover_qnx.h"

#include "cp_log.h"
#include "usb_hangrec.h"

#undef TAG                               /* the host tests include several of these files */
#define TAG "usb-recover"

#ifdef __QNXNTO__

#include <devctl.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <process.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <spawn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/procfs.h>
#include <sys/syspage.h>

#include <hw/pci.h>

#include "cpl_paths.h"
#include "net/cp_cycles.h"

#define IO_USB "/sbin/io-usb"
#define GONE_WAIT_MS 20000               /* one that had faulted took up to 14 s to go after SIGKILL */
#define HC_VENDOR 0x1131u                /* Philips ISP1561/1562: two OHCI functions and an EHCI one */
#define PCI_CMD 0x04
#define PCI_BAR0 0x10
#define PCI_CMD_MEM 2u
#define PCI_CMD_MASTER 4u

static const struct hc {
    unsigned device, index;
    const char *name;
} kHc[3] = {{0x1561, 0, "OHCI 0"}, {0x1561, 1, "OHCI 1"}, {0x1562, 0, "EHCI"}};

static void sleep_ms(int ms)
{
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

/* io-usb's pid, 0 if it does not run, -1 if /proc cannot be read. */
static int io_usb_pid(void)
{
    DIR *d = opendir("/proc");
    struct dirent *e;
    int found = 0;
    if (!d)
        return -1;
    while (!found && (e = readdir(d)) != NULL) {
        int pid = atoi(e->d_name), fd;
        char path[40];
        union {
            procfs_debuginfo i;
            char room[1100];
        } u;
        if (pid <= 1)
            continue;
        snprintf(path, sizeof(path), "/proc/%d/as", pid);
        if ((fd = open(path, O_RDONLY)) < 0)
            continue;
        memset(&u, 0, sizeof(u));
        if (devctl(fd, DCMD_PROC_MAPDEBUG_BASE, &u, sizeof(u), NULL) == EOK) {
            const char *s;
            u.room[sizeof(u) - 1] = 0;
            s = strrchr(u.i.path, '/');
            if (!strcmp(s ? s + 1 : u.i.path, "io-usb"))
                found = pid;
        }
        close(fd);
    }
    closedir(d);
    return found;
}

/* The running io-usb: its program and command line, taken from the process itself. */
#define CMD_ARGS 12
#define ARG_MAX_LEN 128
static struct iousb_cmd {
    int pid;                             /* 0: not read yet */
    char path[128];
    int argc;
    char arg[CMD_ARGS][ARG_MAX_LEN];
} g_cmd;

#define DLL_PATH "/proc/boot:/lib:/usr/lib:/lib/dll"

/* len bytes at addr of the process whose /proc/<pid>/as is fd. 0 or -1. */
static int as_read(int fd, uint32_t addr, void *out, unsigned len)
{
    if (lseek64(fd, (off64_t)addr, SEEK_SET) == (off64_t)-1)
        return -1;
    return read(fd, out, len) == (int)len ? 0 : -1;
}

/* The argument at addr into out. next: where the string after it starts, 0 if not known. getsubopt() puts a NUL over
 * each comma of a string it takes apart: up to next, such a NUL is a comma again. 0 or -1. */
static int as_arg(int fd, uint32_t addr, uint32_t next, char *out)
{
    unsigned n = next > addr && next - addr <= ARG_MAX_LEN ? next - addr : 0, i;
    memset(out, 0, ARG_MAX_LEN);
    for (i = 0; i < (n ? n : ARG_MAX_LEN); i++) {
        if (as_read(fd, addr + i, &out[i], 1) != 0)
            return -1;
        if (!n && !out[i])
            break;
    }
    if (out[ARG_MAX_LEN - 1])
        return -1;                       /* longer than any of io-usb's */
    while (n && !out[n - 1])
        n--;
    for (i = 0; i < n; i++)
        if (!out[i])
            out[i] = ',';
    for (i = 0; out[i]; i++)
        if (out[i] < ' ' || out[i] > '~')
            return -1;
    return 0;
}

/* The command line from the process's first stack: argc, argv[], NULL, the environment (crt1's _start reads it there,
 * pidin too). 0 or -1. */
static int read_args(int fd, uint32_t stack, struct iousb_cmd *c)
{
    uint32_t argc, argv[CMD_ARGS + 2];   /* with the NULL and the environment's first string */
    unsigned i;
    if (as_read(fd, stack, &argc, sizeof(argc)) != 0 || argc < 1 || argc > CMD_ARGS ||
        as_read(fd, stack + 4, argv, (argc + 2) * sizeof(argv[0])) != 0 || argv[argc] != 0)
        return -1;
    for (i = 0; i < argc; i++)
        if (as_arg(fd, argv[i], i + 1 < argc ? argv[i + 1] : argv[argc + 1], c->arg[i]) != 0)
            return -1;
    c->argc = (int)argc;
    return 0;
}

/* Program and command line of io-usb, process pid, into c. 0 or -1 (logged). */
static int read_cmd(int pid, struct iousb_cmd *c)
{
    union {
        procfs_debuginfo i;
        char room[1100];
    } u;
    procfs_info info;
    char as[40];
    const char *why = NULL;
    int fd;
    memset(c, 0, sizeof(*c));
    memset(&u, 0, sizeof(u));
    snprintf(as, sizeof(as), "/proc/%d/as", pid);
    if ((fd = open(as, O_RDONLY)) < 0) {
        LOGW(TAG, "io-usb (pid %d): %s errno %d", pid, as, errno);
        return -1;
    }
    if (devctl(fd, DCMD_PROC_MAPDEBUG_BASE, &u, sizeof(u), NULL) != EOK)
        why = "program";
    else if (devctl(fd, DCMD_PROC_INFO, &info, sizeof(info), NULL) != EOK ||
             read_args(fd, (uint32_t)info.initial_stack, c) != 0)
        why = "command line";
    close(fd);
    if (!why) {
        u.room[sizeof(u) - 1] = 0;
        /* The kernel leaves out the first slash ("sbin/io-usb"). */
        if (snprintf(c->path, sizeof(c->path), "%s%s", u.i.path[0] == '/' ? "" : "/", u.i.path) >=
            (int)sizeof(c->path))
            why = "program";
    }
    if (why) {
        LOGW(TAG, "io-usb (pid %d): its %s cannot be read", pid, why);
        return -1;
    }
    c->pid = pid;
    return 0;
}

/* Can path be opened, read and run as a program or DLL (an ELF file)? 0 or the errno. */
static int elf_errno(const char *path, int mode)
{
    char magic[4];
    int fd, n;
    if (access(path, mode) != 0 || (fd = open(path, O_RDONLY)) < 0)
        return errno;
    n = read(fd, magic, sizeof(magic));
    close(fd);
    return n == (int)sizeof(magic) && !memcmp(magic, "\177ELF", 4) ? 0 : ENOEXEC;
}

/* The DLL of io-usb's option "-d<name>": devu-<name>.so in DLL_PATH, or name itself if it is a path. 0 or an errno. */
static int dll_errno(const char *name)
{
    const char *dir = DLL_PATH;
    if (strchr(name, '/'))
        return elf_errno(name, R_OK);
    for (;;) {
        char path[ARG_MAX_LEN + 48];
        int len = (int)strcspn(dir, ":");
        snprintf(path, sizeof(path), "%.*s/devu-%s.so", len, dir, name);
        if (elf_errno(path, R_OK) == 0)
            return 0;
        if (!dir[len])
            return ENOENT;
        dir += len + 1;
    }
}

/* What is left where io-usb was: once, for the log. */
static void log_dir_of(const char *path)
{
    static int logged;
    char dir[128], names[400] = "";
    const char *slash = strrchr(path, '/');
    unsigned at = 0, n = 0;
    struct dirent *e;
    DIR *d;
    if (logged++ || !slash)
        return;
    snprintf(dir, sizeof(dir), "%.*s", slash == path ? 1 : (int)(slash - path), path);
    if (!(d = opendir(dir))) {
        LOGI(TAG, "%s: errno %d", dir, errno);
        return;
    }
    while ((e = readdir(d)) != NULL) {
        n++;
        if (at + strlen(e->d_name) + 2 < sizeof(names))
            at += (unsigned)sprintf(names + at, " %s", e->d_name);
    }
    closedir(d);
    LOGI(TAG, "%s has %u entries:%s", dir, n, names);
}

static void cmd_text(const struct iousb_cmd *c, char *out, size_t size)
{
    size_t at = 0;
    int i;
    out[0] = 0;
    for (i = 1; i < c->argc && at < size; i++)
        at += (size_t)snprintf(out + at, size - at, " %s", c->arg[i]);
}

/* Reads the command of io-usb, process pid, and looks whether it could be started with it again: 0, or -1 with the
 * reason logged. */
static int iousb_check(int pid)
{
    struct iousb_cmd c;
    char args[400];
    int err, i, dlls = 0;
    if (read_cmd(pid, &c) != 0)
        return -1;
    cmd_text(&c, args, sizeof(args));
    g_cmd = c;
    if ((err = elf_errno(c.path, X_OK)) != 0) {
        LOGW(TAG, "io-usb (pid %d) runs %s%s, but it could not be started again: %s errno %d", pid, c.path, args,
             c.path, err);
        log_dir_of(c.path);
        return -1;
    }
    for (i = 1; i < c.argc; i++) {
        const char *name = c.arg[i] + 2;
        if (strncmp(c.arg[i], "-d", 2) != 0)
            continue;
        if (!*name && (++i >= c.argc || !*(name = c.arg[i])))
            break;
        dlls++;
        if ((err = dll_errno(name)) != 0) {
            LOGW(TAG, "io-usb (pid %d) runs %s%s, but it could not be started again: DLL %s errno %d", pid, c.path,
                 args, name, err);
            return -1;
        }
    }
    if (!dlls) {
        LOGW(TAG, "io-usb (pid %d) runs %s%s, but it could not be started again: no controller in it", pid, c.path,
             args);
        return -1;
    }
    LOGI(TAG, "io-usb (pid %d) runs %s%s: it could be started again", pid, c.path, args);
    return 0;
}

/* 1 once io-usb's name and its process are gone, 0 after ms. */
static int wait_gone(int pid, int ms)
{
    int t;
    for (t = 0; t < ms; t += 50) {
        if (access(CPL_IO_USB, F_OK) != 0 &&
            ((kill(pid, 0) != 0 && errno == ESRCH) || (t % 1000 == 950 && io_usb_pid() == 0)))
            return 1;
        sleep_ms(50);
    }
    return 0;
}

/* ---------------- the controllers ---------------- */

struct hc_at {
    unsigned bus, devfunc;
    uint32_t cmd;                        /* command (low half) and status */
    uint32_t bar;
};

static int hc_find(const struct hc *h, struct hc_at *a)
{
    memset(a, 0, sizeof(*a));
    if (pci_find_device(h->device, HC_VENDOR, h->index, &a->bus, &a->devfunc) != PCI_SUCCESS)
        return -1;
    if (pci_read_config32(a->bus, a->devfunc, PCI_CMD, 1, &a->cmd) != PCI_SUCCESS ||
        pci_read_config32(a->bus, a->devfunc, PCI_BAR0, 1, &a->bar) != PCI_SUCCESS)
        return -1;
    return 0;
}

/* Writes the command half only: the status half's bits are cleared by writing 1. */
static int hc_command(const struct hc_at *a, uint32_t cmd)
{
    uint16_t v = (uint16_t)cmd;
    return pci_write_config16(a->bus, a->devfunc, PCI_CMD, 1, &v) == PCI_SUCCESS ? 0 : -1;
}

/* Map controller registers. PCI and CPU addresses are 1:1 on the CIC (CpuMemTranslation 0x0). */
static volatile uint32_t *hc_map(const struct hc_at *a)
{
    void *p;
    if (!(a->cmd & PCI_CMD_MEM) || (a->bar & 1) || !(a->bar & ~0xfu) || a->bar == 0xffffffffu)
        return NULL;
    p = mmap_device_memory(NULL, 0x100, PROT_READ | PROT_WRITE | PROT_NOCACHE, 0, a->bar & ~0xfu);
    return p == MAP_FAILED ? NULL : (volatile uint32_t *)p;
}

static void hc_unmap(volatile uint32_t *r)
{
    munmap_device_memory((void *)r, 0x100);
}

/* EHCI registers, as words from the operational registers' start. */
#define USBCMD 0
#define USBSTS 1
#define USBINTR 2
#define FRINDEX 3
#define CTRLDSSEGMENT 4
#define PERIODICLISTBASE 5
#define ASYNCLISTADDR 6
#define CONFIGFLAG 0x10
#define PORTSC 0x11
#define PORT_CONNECTED 0x1u
#define PORT_CHANGES 0x2au               /* connect, enable and over-current change: cleared by writing 1 */
#define PORT_ENABLED 0x4u
#define PORT_OVER_CURRENT 0x10u
#define PORT_SUSPENDED 0x80u
#define PORT_RESET 0x100u
#define PORT_POWER 0x1000u
#define PORT_OWNER 0x2000u               /* an OHCI controller has the port */
#define CMD_RS 0x1u                      /* USBCMD */
#define CMD_HCRESET 0x2u
#define CMD_PSE 0x10u
#define CMD_ASE 0x20u
#define CMD_IAAD 0x40u
#define CMD_LHCRST 0x80u
#define STS_HSE 0x10u                    /* USBSTS */
#define STS_HALTED 0x1000u
#define STS_ASS 0x8000u
#define HCS_PPC 0x10u                    /* HCSPARAMS: port power can be switched */

/* Where the EHCI's operational registers start, in words (CAPLENGTH); 0 if these are not an EHCI's. */
static unsigned ehci_op(volatile uint32_t *r)
{
    unsigned op = (r[0] & 0xff) / 4;
    return op < 4 || op > 0x20 / 4 ? 0 : op;
}

static unsigned ehci_ports(volatile uint32_t *r)
{
    unsigned n = r[1] & 0xf;
    return n > 4 ? 4 : n;
}

/* One look at a time: the phone's two writer threads may come at once, and pci_detach() is the whole process's. */
static pthread_mutex_t g_look = PTHREAD_MUTEX_INITIALIZER;

/* The EHCI's registers, or NULL (logged). ehci_close() after it. */
static volatile uint32_t *ehci_open(int *pci, unsigned *op)
{
    struct hc_at a;
    volatile uint32_t *r = NULL;
    pthread_mutex_lock(&g_look);
    if ((*pci = pci_attach(0)) == -1) {
        LOGW(TAG, "EHCI: pci_attach errno %d", errno);
        pthread_mutex_unlock(&g_look);
        return NULL;
    }
    if (hc_find(&kHc[2], &a) == 0 && (r = hc_map(&a)) != NULL && !(*op = ehci_op(r))) {
        hc_unmap(r);
        r = NULL;
    }
    if (!r) {
        LOGW(TAG, "EHCI: registers not mapped");
        pci_detach((unsigned)*pci);
        pthread_mutex_unlock(&g_look);
    }
    return r;
}

static void ehci_close(volatile uint32_t *r, int pci)
{
    hc_unmap(r);
    pci_detach((unsigned)pci);
    pthread_mutex_unlock(&g_look);
}

void cp_ehci_log(const char *when)
{
    struct hc_at a;
    volatile uint32_t *r;
    char ports[80] = "";
    int h;
    unsigned i, n, op, at = 0;
    pthread_mutex_lock(&g_look);
    if ((h = pci_attach(0)) == -1) {
        cp_hangrec(CP_LOG_WARN, TAG, "EHCI %s: pci_attach errno %d", when, errno);
        pthread_mutex_unlock(&g_look);
        return;
    }
    if (hc_find(&kHc[2], &a) != 0) {
        cp_hangrec(CP_LOG_WARN, TAG, "EHCI %s: not found on PCI", when);
    } else if (!(r = hc_map(&a))) {
        cp_hangrec(CP_LOG_WARN, TAG, "EHCI %s: PCI command/status %08x BAR0 %08x, registers not mapped", when, (unsigned)a.cmd,
             (unsigned)a.bar);
    } else {
        op = (r[0] & 0xff) / 4;          /* CAPLENGTH: where the operational registers start */
        n = r[1] & 0xf;                  /* HCSPARAMS: ports */
        if (op < 4 || op > 0x20 / 4) {
            cp_hangrec(CP_LOG_WARN, TAG, "EHCI %s: PCI command/status %08x, capability register %08x is not an EHCI's", when,
                 (unsigned)a.cmd, (unsigned)r[0]);
        } else {
            for (i = 0; i < n && i < 4 && at < sizeof(ports); i++)
                at += (unsigned)snprintf(ports + at, sizeof(ports) - at, " %08x", (unsigned)r[op + 0x11 + i]);
            /* USBSTS 0x1000 halted, 0x10 host system error; PCI status (upper half) 0x2000 master abort,
             * 0x1000 target abort, 0x8000 parity; PORTSC 1 connected, 4 enabled, 0x100 in reset. */
            cp_hangrec(CP_LOG_INFO, TAG, "EHCI %s: PCI command/status %08x, USBCMD %08x USBSTS %08x%s USBINTR %08x FRINDEX %08x, ports%s",
                 when, (unsigned)a.cmd, (unsigned)r[op], (unsigned)r[op + 1],
                 r[op + 1] & 0x1000 ? " (HALTED)" : "", (unsigned)r[op + 2], (unsigned)r[op + 3], ports);
        }
        hc_unmap(r);
    }
    pci_detach((unsigned)h);
    pthread_mutex_unlock(&g_look);
}

/* Two lines: PCI configuration space 0x00-0x4F, and the registers from 0x60 to 0x7F. The ISP1562's data sheet (rev. 03)
 * gives the EHCI function 256 bytes at BAR0, CONFIGFLAG at 0x60, PORTSC at 0x64 and 0x68, calls 0x6C and 0x70 reserved,
 * and has no side effect of reading any of them. */
void cp_ehci_log_chip(const char *when)
{
    struct hc_at a;
    volatile uint32_t *r;
    char text[20 * 9 + 1] = "";
    int h, i;
    pthread_mutex_lock(&g_look);
    if ((h = pci_attach(0)) != -1) {
        if (hc_find(&kHc[2], &a) == 0) {
            for (i = 0; i < 20; i++) {
                uint32_t v = 0xffffffffu;
                (void)pci_read_config32(a.bus, a.devfunc, (unsigned)i * 4, 1, &v);
                snprintf(text + i * 9, 10, " %08x", (unsigned)v);
            }
            cp_hangrec(CP_LOG_INFO, TAG, "EHCI %s: PCI configuration 00-4F:%s", when, text);
            if ((r = hc_map(&a)) != NULL) {
                for (i = 0; i < 8; i++)
                    snprintf(text + i * 9, 10, " %08x", (unsigned)r[0x60 / 4 + i]);
                cp_hangrec(CP_LOG_INFO, TAG, "EHCI %s: registers 60-7F:%s, HCSPARAMS %08x HCCPARAMS %08x", when, text,
                           (unsigned)r[1], (unsigned)r[2]);
                hc_unmap(r);
            }
        }
        pci_detach((unsigned)h);
    }
    pthread_mutex_unlock(&g_look);
}

void cp_ehci_log_ports(const char *when)
{
    volatile uint32_t *r;
    unsigned op = 0, i;
    int pci;
    if (!(r = ehci_open(&pci, &op)))     /* logged there */
        return;
    LOGI(TAG, "EHCI %s: USBCMD %08x USBSTS %08x CF %u HCSPARAMS %08x", when, (unsigned)r[op + USBCMD],
         (unsigned)r[op + USBSTS], (unsigned)(r[op + CONFIGFLAG] & 1), (unsigned)r[1]);
    for (i = 0; i < ehci_ports(r); i++) {
        uint32_t v = r[op + PORTSC + i];
        /* Connected, connect change, enabled, over-current now, over-current change, power, an OHCI has the port, line
         * status (0 SE0, 1 K, 2 J). io-usb clears change bits as it polls, so a past one may not show. The phone is
         * on port 0, the one to judge: 00001005 with a phone. Port 1 normally reads 00000000, so PP0 there is no fault
         * (cp_ehci_log's lines from a car). */
        LOGI(TAG, "EHCI %s: port %u %08x CCS%u CSC%u PE%u OCA%u OCC%u PP%u PO%u LS%u%s", when, i, (unsigned)v,
             (unsigned)(v & 1), (unsigned)(v >> 1 & 1), (unsigned)(v >> 2 & 1), (unsigned)(v >> 4 & 1),
             (unsigned)(v >> 5 & 1), (unsigned)(v >> 12 & 1), (unsigned)(v >> 13 & 1), (unsigned)(v >> 10 & 3),
             v & PORT_OVER_CURRENT ? " OVER-CURRENT" : "");
    }
    ehci_close(r, pci);
}

/* Is [phys, phys + len) in the CIC's RAM? A read outside it could take HmiMain down. */
static int is_ram(uint32_t phys, unsigned len)
{
    const struct asinfo_entry *as = SYSPAGE_ENTRY(asinfo);
    const char *names = SYSPAGE_ENTRY(strings)->data;
    unsigned i, n = _syspage_ptr->asinfo.entry_size / sizeof(*as);
    for (i = 0; i < n; i++)
        if (!strcmp(names + as[i].name, "ram") && phys >= as[i].start && (uint64_t)phys + len - 1 <= as[i].end)
            return 1;
    return 0;
}

/* n words of io-usb's descriptors (it maps them uncached too). 0 or -1. */
static int read_ram(uint32_t phys, uint32_t *out, unsigned n)
{
    volatile uint32_t *p;
    unsigned i, off = phys & 0xfff;
    void *m;
    if ((phys & 0x1f) || off + n * 4 > 0x1000 || !is_ram(phys, n * 4))
        return -1;
    m = mmap_device_memory(NULL, 0x1000, PROT_READ | PROT_NOCACHE, 0, phys & ~0xfffu);
    if (m == MAP_FAILED)
        return -1;
    p = (volatile uint32_t *)m + off / 4;
    for (i = 0; i < n; i++)
        out[i] = p[i];
    munmap_device_memory(m, 0x1000);
    return 0;
}

/* Does the controller still run the async list? Where its list pointer is and the token of the queue it was on first,
 * LOOKS times 20 ms apart. Only reads. */
#define LOOKS 8
static void log_async(volatile uint32_t *r, unsigned op)
{
    uint32_t f0 = r[op + FRINDEX], qh = r[op + ASYNCLISTADDR] & ~0x1fu, q[7];
    char at[LOOKS * 9 + 1], token[LOOKS * 9 + 1];
    uint32_t a0 = 0, t0 = 0;
    int i, moved = 0;
    for (i = 0; i < LOOKS; i++) {
        uint32_t a = r[op + ASYNCLISTADDR], t = read_ram(qh, q, 7) == 0 ? q[6] : 0xffffffffu;
        if (i == 0) {
            a0 = a;
            t0 = t;
        }
        moved |= a != a0 || t != t0;
        snprintf(at + i * 9, 10, " %08x", (unsigned)a);
        snprintf(token + i * 9, 10, " %08x", (unsigned)t);
        if (i < LOOKS - 1)
            sleep_ms(20);
    }
    cp_hangrec(CP_LOG_INFO, TAG, "EHCI async list, %d looks 20 ms apart: at%s, QH %08x token%s: %s; USBCMD %08x USBSTS %08x FRINDEX %08x "
              "-> %08x", LOOKS, at, (unsigned)qh, token, moved ? "moving" : "NOT MOVING", (unsigned)r[op + USBCMD],
         (unsigned)r[op + USBSTS], (unsigned)f0, (unsigned)r[op + FRINDEX]);
}

/* The list of bulk and control queues at one moment. */
#define LIST_MAX 24
struct look {
    uint32_t at, frindex;
    unsigned n;
    uint32_t word[LIST_MAX][3];          /* of each queue: qTD now, next, token */
    uint32_t qh, td;                     /* a queue whose last transfer is done while its next one is ready; 0: none */
    int out;                             /* that one is a bulk OUT's */
    int partly;                          /* a bulk IN is active and has got a part of its bytes, not all */
};

static void look_list(volatile uint32_t *r, unsigned op, struct look *l)
{
    uint32_t head = r[op + ASYNCLISTADDR] & ~0x1fu, at = head, q[7], t[3];
    memset(l, 0, sizeof(*l));
    l->at = head;
    l->frindex = r[op + FRINDEX];
    while (l->n < LIST_MAX && read_ram(at, q, 7) == 0) {
        int bulk = (q[1] >> 8 & 0xf) != 0;
        l->word[l->n][0] = q[3];
        l->word[l->n][1] = q[4];
        l->word[l->n++][2] = q[6];
        /* Token: 0x80 active, 0x40 halted; bits 8-9 0 OUT, 1 IN; bits 16-30 bytes left. */
        if (!l->out && !(q[6] & 0xc0) && !(q[4] & 1) && read_ram(q[4] & ~0x1fu, t, 3) == 0 && (t[2] & 0x80)) {
            int out = bulk && !(q[6] & 0x300) && !(t[2] & 0x300);
            if (out || !l->qh) {
                l->qh = at;
                l->td = q[4];
                l->out = out;
            }
        }
        /* The transfer's descriptor keeps the length it was given until the transfer ends. */
        if (bulk && (q[6] & 0x3c0) == 0x180 && read_ram(q[3] & ~0x1fu, t, 3) == 0 && (t[2] & 0x3c0) == 0x180 &&
            (q[6] >> 16 & 0x7fff) < (t[2] >> 16 & 0x7fff))
            l->partly = 1;
        at = q[0] & ~0x1fu;
        if ((q[0] & 1) || at == head)
            break;
    }
}

/* A queue whose last transfer is done (neither active nor halted) while its next one is ready: 1 and which, or 0. */
static int waiting_queue(volatile uint32_t *r, unsigned op, uint32_t *qh, uint32_t *td)
{
    struct look l;
    look_list(r, op, &l);
    *qh = l.qh;
    *td = l.td;
    return l.qh != 0;
}

/* A device on a port, enabled, neither suspended nor in reset. */
static int port_runs(volatile uint32_t *r, unsigned op)
{
    unsigned i;
    for (i = 0; i < ehci_ports(r); i++)
        if ((r[op + PORTSC + i] & (PORT_CONNECTED | PORT_ENABLED | PORT_SUSPENDED | PORT_RESET | PORT_OWNER)) ==
            (PORT_CONNECTED | PORT_ENABLED))
            return 1;
    return 0;
}

#define EARLY_LOOKS 5                    /* 15 ms apart */
static int stuck_early(volatile uint32_t *r, unsigned op)
{
    struct look first, l;
    uint32_t before = 0;
    int i;
    for (i = 0; i < EARLY_LOOKS; i++) {
        if (i)
            sleep_ms(15);
        if ((r[op + USBCMD] & (CMD_RS | CMD_ASE)) != (CMD_RS | CMD_ASE) ||
            (r[op + USBSTS] & (STS_ASS | STS_HALTED | STS_HSE)) != STS_ASS || !port_runs(r, op))
            return 0;
        look_list(r, op, &l);
        if (!l.out || !l.partly)
            return 0;
        if (!i)
            first = l;
        else if (l.frindex == before || l.at != first.at || l.n != first.n || l.qh != first.qh ||
                 l.td != first.td || memcmp(l.word, first.word, sizeof(l.word)) != 0)
            return 0;
        before = l.frindex;
    }
    return 1;
}

/* Running, and one queue does not get its ready transfer, 4 looks 20 ms apart: which. A queue that waits for the phone
 * only has its transfer already, so a quiet link does not look like that. */
static int stuck_loose(volatile uint32_t *r, unsigned op, uint32_t *qh, uint32_t *td)
{
    uint32_t qh0 = 0, td0 = 0;
    int i, stuck = (r[op + USBCMD] & (CMD_RS | CMD_ASE)) == (CMD_RS | CMD_ASE);
    for (i = 0; i < 4 && stuck; i++) {
        if (i)
            sleep_ms(20);
        stuck = waiting_queue(r, op, qh, td) && (i == 0 || (*qh == qh0 && *td == td0));
        qh0 = *qh;
        td0 = *td;
    }
    return stuck;
}

int cp_ehci_async_stuck(int early)
{
    volatile uint32_t *r;
    unsigned op = 0;
    uint32_t qh = 0, td = 0;
    int pci, stuck;
    if (!(r = ehci_open(&pci, &op)))
        return -1;
    stuck = early ? stuck_early(r, op) : stuck_loose(r, op, &qh, &td);
    ehci_close(r, pci);
    return stuck;
}

#define QLOG(level, ...) (pass == 1 ? cp_hangrec(level, TAG, __VA_ARGS__) : cp_log(level, TAG, __VA_ARGS__))
void cp_ehci_log_queues(int quick)
{
    volatile uint32_t *r;
    unsigned op = 0, i;
    int pci, pass, passes = !quick && CP_LOG_ON(CP_LOG_INFO) ? 2 : 1;
    if (!(r = ehci_open(&pci, &op)))
        return;
    /* The second pass goes into the log only: the hang's record on the disk stays small. */
    for (pass = 1; pass <= passes; pass++) {
        uint32_t head = r[op + ASYNCLISTADDR] & ~0x1fu, at = head, q[12], td[8];
        QLOG(CP_LOG_INFO, "EHCI queues, pass %d: USBSTS %08x FRINDEX %08x, async list at %08x", pass,
             (unsigned)r[op + USBSTS], (unsigned)r[op + FRINDEX], (unsigned)head);
        for (i = 0; i < 24; i++) {
            if (read_ram(at, q, 12) != 0) {
                QLOG(CP_LOG_WARN, "  QH %08x: not readable", (unsigned)at);
                break;
            }
            /* The next transfer waiting in this queue: its token, if there is one. */
            td[2] = 0;
            if (!(q[4] & 1) && read_ram(q[4] & ~0x1fu, td, 3) != 0)
                td[2] = 0xffffffffu;
            /* Token: 0x80 active, 0x40 halted, 0x20 buffer, 0x10 babble, 0x08 transaction error; bits 16-30 bytes
             * left. Active in both passes and nothing moving: the phone does not answer. */
            QLOG(CP_LOG_INFO, "  QH %08x: next %08x, device %u endpoint %u%s, caps %08x, qTD now %08x next %08x, token %08x, "
                      "next's token %08x", (unsigned)at, (unsigned)q[0], (unsigned)(q[1] & 0x7f),
                 (unsigned)(q[1] >> 8 & 0xf), q[1] & 0x8000 ? " (head)" : "", (unsigned)q[2], (unsigned)q[3],
                 (unsigned)q[4], (unsigned)q[6], (unsigned)td[2]);
            /* A bulk IN under way: the whole queue head and its transfer's descriptor. An overlay that is not of this
             * descriptor (buffer pages, bytes, toggle) would be a stale one. */
            if (pass == 1 && (q[1] >> 8 & 0xf) && (q[6] & 0x380) == 0x180) {
                QLOG(CP_LOG_INFO, "    all of it: %08x %08x %08x %08x %08x %08x %08x %08x %08x %08x %08x %08x",
                     (unsigned)q[0], (unsigned)q[1], (unsigned)q[2], (unsigned)q[3], (unsigned)q[4], (unsigned)q[5],
                     (unsigned)q[6], (unsigned)q[7], (unsigned)q[8], (unsigned)q[9], (unsigned)q[10], (unsigned)q[11]);
                if (read_ram(q[3] & ~0x1fu, td, 8) == 0)
                    QLOG(CP_LOG_INFO, "    its qTD %08x: next %08x %08x, token %08x, buffers %08x %08x %08x %08x %08x",
                         (unsigned)(q[3] & ~0x1fu), (unsigned)td[0], (unsigned)td[1], (unsigned)td[2], (unsigned)td[3],
                         (unsigned)td[4], (unsigned)td[5], (unsigned)td[6], (unsigned)td[7]);
                else
                    QLOG(CP_LOG_INFO, "    its qTD %08x: not readable", (unsigned)(q[3] & ~0x1fu));
            }
            at = q[0] & ~0x1fu;
            if ((q[0] & 1) || at == head)
                break;
        }
        if (pass < passes)
            sleep_ms(20);
    }
    if (!quick)
        log_async(r, op);
    ehci_close(r, pci);
}

/* ---------------- a stopped controller, got going under io-usb ----------------
 *
 * The controller stands still in a queue of the async list, that queue's transfer active, no error bit set, while it
 * goes on sending SOFs. The queues are in memory and in order: what has to go is the state inside the controller. Three
 * ways, all while io-usb runs and the phone stays connected; by itself only the first is tried (FAST_LAST):
 *
 * (a) The async schedule off (ASE, then ASS follows), its list pointer set to the list's head, and on. SOFs go on.
 * (b) The controller halted and started (RUN, HCHalted), its registers given back.
 * (c) A light reset (LHCRST): the controller stopped, reset without its ports ("without affecting the state of the ports or
 *     the relationship to the companion host controllers", ISP1562 data sheet, USBCMD), its registers given back as
 *     io-usb had them, started. In the cars (a) without the list pointer did not help, and after (c) it took up
 *     transfers but no data came.
 * No SOFs during (b) and (c). A device takes 3 ms without them for a suspend, so it has to be over well before.
 * devu-ehci.so has the same reset, but waits in steps of 10 ms: in the cars the phone was gone just after it.
 * Never HCRESET: that resets the ports too.
 *
 * io-usb meanwhile. The CIC has one CPU, and devu-ehci.so touches registers and queues only in threads: its interrupt
 * "handler" is a thread too (InterruptAttachEvent, priority 21; read in its disassembly). So the register work is done
 * in one go by a thread at priority 63, FIFO, that calls nothing that blocks: no thread of io-usb runs from its first
 * look at the registers to its last write. No interrupt has to be masked. What is left:
 *  - A thread of io-usb stopped halfway. Its queue edits are single writes that leave a list the controller can walk, at
 *    every point. Of the registers it changes USBCMD by read-modify-write (IAAD): so USBCMD ends as it was. If it is
 *    amid a reset of its own (RUN off, or a system error or halt to handle), nothing is done.
 *  - Its interrupt thread takes a halted controller for a fault and resets it. So the section ends only when HCHalted
 *    is gone again (or never goes: then that is the right thing for it to do). A reset that does not end in 5 ms is the
 *    other exception: the CPU is let go between further looks, with the controller's interrupts off by then.
 *  - An interrupt it has yet to handle: USBSTS would lose it. Then this waits, outside the section.
 *  - A doorbell (IAAD) that was not answered: rung again after (b) or (c); (a) is left out, it must not be set with ASE off.
 *  - ASYNCLISTADDR can point at a queue that io-usb has unlinked by now: all three start at the list's head, as io-usb does.
 * Not covered: a packet the controller has acknowledged but not written back is lost, as with io-usb's own reset. */
#ifndef EHCI_RD                          /* else a host test's controller */
#define EHCI_RD(r, i) ((r)[i])
#define EHCI_WR(r, i, v) ((r)[i] = (v))
#define FAST_NS() cp_cycles_ns()
#define FAST_PRIO 63                     /* nothing of io-usb's or the CIC's is above it */
#endif
/* ---------------- the controller's PCI settings ----------------
 *
 * The CIC sets the EHCI function's cache line size to 0 and its latency timer to 0x20. Version r1225b set 8 words and 0x80
 * in every other session, against the hangs; it hung with either, so that is gone. A process that was killed in such a
 * session left its values in the controller, where they stay until the CIC restarts. */
#define PCI_LINE 0x0c                    /* cache line size, latency timer, header type, BIST */
#define PCI_LATENCY 0x0d
#define EHCI_ID 0x15621131u
#define EHCI_CLASS 0x0c0320u
#define STOCK_LINE 0x00u
#define STOCK_LATENCY 0x20u
#define TEST_LINE 0x08u
#define TEST_LATENCY 0x80u

/* Is this an ISP1562? The ISP1561's EHCI has the same PCI identity, but four ports and other offsets. */
static int is_1562(const struct hc_at *a)
{
    volatile uint32_t *r = hc_map(a);
    int is;
    if (!r)
        return 0;
    is = ehci_op(r) == 0x20 / 4 && (EHCI_RD(r, 1) & 0xf) == 2;
    hc_unmap(r);
    return is;
}

void cp_ehci_pci_stock(void)
{
    static int done;                     /* the opening thread's own */
    struct hc_at a;
    uint32_t id = 0, class = 0, was = 0, now = 0;
    char line = (char)STOCK_LINE, latency = (char)STOCK_LATENCY;
    int h;
    if (done)
        return;
    pthread_mutex_lock(&g_look);
    if ((h = pci_attach(0)) != -1) {
        if (hc_find(&kHc[2], &a) == 0 && pci_read_config32(a.bus, a.devfunc, 0, 1, &id) == PCI_SUCCESS &&
            id == EHCI_ID && pci_read_config32(a.bus, a.devfunc, 8, 1, &class) == PCI_SUCCESS &&
            class >> 8 == EHCI_CLASS && pci_read_config32(a.bus, a.devfunc, PCI_LINE, 1, &was) == PCI_SUCCESS) {
            unsigned l = was & 0xff, t = was >> 8 & 0xff;
            done = 1;
            if ((l == TEST_LINE || t == TEST_LATENCY) && (l == TEST_LINE || l == STOCK_LINE) &&
                (t == TEST_LATENCY || t == STOCK_LATENCY) && !(was >> 24) && is_1562(&a)) {
                int rc = pci_write_config8(a.bus, a.devfunc, PCI_LINE, 1, &line);
                if (pci_write_config8(a.bus, a.devfunc, PCI_LATENCY, 1, &latency) != PCI_SUCCESS)
                    rc = -1;
                (void)pci_read_config32(a.bus, a.devfunc, PCI_LINE, 1, &now);
                LOGW(TAG, "EHCI: PCI 0C read %08x, an earlier version's test values: %s (%08x now)", (unsigned)was,
                     rc == PCI_SUCCESS && now == ((was & 0xffff0000u) | STOCK_LATENCY << 8 | STOCK_LINE)
                         ? "put back to the CIC's" : "NOT PUT BACK", (unsigned)now);
            }
        }
        pci_detach((unsigned)h);
    }
    pthread_mutex_unlock(&g_look);
}

/* ---------------- a stopped controller, within the session ---------------- */

#define FAST_ASS_US 2000
#define FAST_ON_US 1000
#define FAST_HALT_US 2000                /* 16 microframes, by the EHCI specification */
#define FAST_RESET_US 5000               /* it should take microseconds. After this the CPU is let go, and looked again */
#define FAST_RESET_LOOKS 100             /* 10 ms apart: as long as devu-ehci.so waits. Then it is started regardless */
#define FAST_RUN_US 500
#define FAST_TRIES 10                    /* while an interrupt waits for io-usb, 2 ms apart */
#define FAST_MOVE_MS 30

#define WATCH_MS 200                     /* after a step: the port is read every 5 ms, and has data moved? */
#define WATCH_PORTS 10                   /* values of the port that are kept */

/* What to do in the section, in this order from call to call. */
enum { FAST_LIST = 1, FAST_HALT = 2, FAST_LIGHT = 4, FAST_FINISH = 8 };
/* The last step taken by itself. In the cars none of the steps ever made data move again (7 hangs), and the phone was
 * gone about 0.1 s after them: after the first one the session ends, for the quickest way to a new one. The others stay
 * as the first step's own way out, when the schedule does not go off. */
#ifndef FAST_LAST
#define FAST_LAST FAST_LIST
#endif

struct fast {
    volatile uint32_t *r, *token;        /* the registers, and the token of the queue it stands in */
    unsigned op, ports;
    uint32_t at, tok, head;              /* ASYNCLISTADDR and that token as they stood still; the list's head queue */
    int unfinished;                      /* the light reset has not ended: 1, and once more regardless: 2 */
    uint64_t t_stop;                     /* when RUN went off */
    int todo, prio;                      /* prio: the thread's own, as the kernel has it */
    /* what came of it */
    const char *refused;                 /* nothing was written, why; pending: worth another try */
    int pending, did;                    /* did: FAST_ bits */
    int cleared;                         /* by the stop: 1 PERIODICLISTBASE, 2 FRINDEX, 4 USBINTR, 8 CONFIGFLAG */
    uint32_t cmd, sts, intr, frindex, port0[2], port1[2], cmd1, sts1, sts_reset, periodic, config, config1;
    int ass_off_us, ass_on_us, halt_us, reset_us, run_us;    /* -1: not in its time */
    unsigned gap_us, held_us;            /* from RUN off to running again: SOFs were gone no longer; the whole section */
};

/* Waits for the bits of mask in register reg to be want. The time in us, or -1 after us. Only reads and the counter. */
static int fast_poll(const struct fast *f, unsigned reg, uint32_t mask, uint32_t want, unsigned us)
{
    uint64_t t0 = FAST_NS(), t;
    unsigned n;
    for (n = 0; ; n++) {
        int is = (EHCI_RD(f->r, f->op + reg) & mask) == want;
        t = cp_cycles_diff(FAST_NS(), t0) / 1000u;
        if (is)
            return (int)t;
        if (t >= us || n > us * 20u)     /* a read takes more than 0.05 us: only if the clock stood still */
            return -1;
    }
}

/* Is all as cp_ehci_fast_unwedge() saw it, and io-usb not in the middle of something? NULL, or why not. */
static const char *fast_check(struct fast *f)
{
    f->pending = 0;
    f->cmd = EHCI_RD(f->r, f->op + USBCMD);
    f->sts = EHCI_RD(f->r, f->op + USBSTS);
    f->intr = EHCI_RD(f->r, f->op + USBINTR);
    if ((f->cmd & (CMD_RS | CMD_PSE | CMD_ASE | CMD_HCRESET | CMD_LHCRST)) != (CMD_RS | CMD_PSE | CMD_ASE))
        return "USBCMD is not as io-usb runs it";
    if (f->sts & (STS_HSE | STS_HALTED))
        return "a system error or halted: io-usb's own reset comes";
    if (f->sts & f->intr & 0x3f) {
        f->pending = 1;
        return "an interrupt waits for io-usb";
    }
    if ((EHCI_RD(f->r, f->op + ASYNCLISTADDR) & ~0x1fu) != f->at || *f->token != f->tok)
        return "the list moves";
    return NULL;
}

/* The end of (b) and (c): it is halted, or its reset is over (or given up on). Everything back and running. */
static void fast_start(struct fast *f)
{
    volatile uint32_t *r = f->r;
    unsigned op = f->op;
    uint32_t base = f->cmd & ~(CMD_RS | CMD_PSE | CMD_ASE | CMD_IAAD);
    f->unfinished = 0;
    f->sts_reset = EHCI_RD(r, op + USBSTS);
    f->config1 = EHCI_RD(r, op + CONFIGFLAG);
    if ((f->config & 1) && !(f->config1 & 1))        /* the reset leaves it; without it the ports go to the OHCIs */
        EHCI_WR(r, op + CONFIGFLAG, f->config);
    if (EHCI_RD(r, 2) & 1)                           /* HCCPARAMS: 64-bit addresses. Not the ISP1562 */
        EHCI_WR(r, op + CTRLDSSEGMENT, 0);
    f->cleared = (EHCI_RD(r, op + PERIODICLISTBASE) != f->periodic) | (EHCI_RD(r, op + FRINDEX) != f->frindex) << 1 |
                 (EHCI_RD(r, op + USBINTR) != f->intr) << 2 | ((f->config ^ f->config1) & 1) << 3;
    EHCI_WR(r, op + PERIODICLISTBASE, f->periodic);
    EHCI_WR(r, op + ASYNCLISTADDR, f->head);
    EHCI_WR(r, op + FRINDEX, f->frindex);
    EHCI_WR(r, op + USBINTR, f->intr);
    EHCI_WR(r, op + USBCMD, base | CMD_RS);
    f->run_us = fast_poll(f, USBSTS, STS_HALTED, 0, FAST_RUN_US);
    f->gap_us = (unsigned)(cp_cycles_diff(FAST_NS(), f->t_stop) / 1000u);
    EHCI_WR(r, op + USBCMD, base | CMD_RS | CMD_PSE | CMD_ASE);
    f->ass_on_us = fast_poll(f, USBSTS, STS_ASS, STS_ASS, FAST_ON_US);
    if ((f->cmd & CMD_IAAD) && f->ass_on_us >= 0)
        EHCI_WR(r, op + USBCMD, base | CMD_RS | CMD_PSE | CMD_ASE | CMD_IAAD);
}

/* RUN off, and what a halt or a reset may clear. f->cmd: USBCMD as io-usb had it. */
static void fast_stop(struct fast *f)
{
    volatile uint32_t *r = f->r;
    unsigned op = f->op;
    f->periodic = EHCI_RD(r, op + PERIODICLISTBASE);
    f->config = EHCI_RD(r, op + CONFIGFLAG);
    f->t_stop = FAST_NS();
    EHCI_WR(r, op + USBCMD, f->cmd & ~(CMD_RS | CMD_PSE | CMD_ASE | CMD_IAAD));
    f->halt_us = fast_poll(f, USBSTS, STS_HALTED, STS_HALTED, FAST_HALT_US);
    f->frindex = EHCI_RD(r, op + FRINDEX);
}

/* The rest of (c), after fast_stop(). Also if it did not halt, as io-usb does: only the reset gets it out of that. */
static void fast_reset(struct fast *f)
{
    volatile uint32_t *r = f->r;
    unsigned op = f->op;
    f->did |= FAST_LIGHT;
    EHCI_WR(r, op + USBINTR, 0);
    EHCI_WR(r, op + USBCMD, (f->cmd & ~(CMD_RS | CMD_PSE | CMD_ASE | CMD_IAAD)) | CMD_LHCRST);
    f->reset_us = fast_poll(f, USBCMD, CMD_LHCRST, 0, FAST_RESET_US);
    if (f->reset_us < 0)
        f->unfinished = 1;               /* what is written now it would forget. No interrupt comes from it meanwhile */
    else
        fast_start(f);
}

/* (b): a controller that does not halt cannot be started again (RUN may be set only when it has): then (c) at once. */
static void fast_halt(struct fast *f)
{
    f->did |= FAST_HALT;
    fast_stop(f);
    if (f->halt_us < 0)
        fast_reset(f);
    else
        fast_start(f);
}

/* (a). 0, or -1: not possible now, or the schedule does not go off. */
static int fast_list(struct fast *f)
{
    volatile uint32_t *r = f->r;
    unsigned op = f->op;
    if ((f->cmd & CMD_IAAD) || !(f->sts & STS_ASS))
        return -1;
    f->did |= FAST_LIST;
    EHCI_WR(r, op + USBCMD, f->cmd & ~CMD_ASE);
    f->ass_off_us = fast_poll(f, USBSTS, STS_ASS, 0, FAST_ASS_US);
    if (f->ass_off_us < 0)
        return -1;
    EHCI_WR(r, op + ASYNCLISTADDR, f->head);         /* allowed with the schedule off, also while it runs */
    EHCI_WR(r, op + USBCMD, f->cmd);
    f->ass_on_us = fast_poll(f, USBSTS, STS_ASS, STS_ASS, FAST_ON_US);
    return 0;
}

/* The section: no system call, nothing that waits for another thread. */
static void fast_section(struct fast *f)
{
    volatile uint32_t *r = f->r;
    unsigned op = f->op, i;
    uint64_t t0 = FAST_NS();
    if (f->todo == FAST_FINISH) {
        if (fast_poll(f, USBCMD, CMD_LHCRST, 0, 100) >= 0 || f->unfinished == 2)
            fast_start(f);
        goto after;
    }
    if ((f->refused = fast_check(f)) != NULL)
        return;
    for (i = 0; i < f->ports; i++)
        f->port0[i] = EHCI_RD(r, op + PORTSC + i);
    if (!(f->port0[0] & PORT_CONNECTED) && !(f->ports > 1 && (f->port0[1] & PORT_CONNECTED))) {
        f->refused = "nothing is connected any more";
        return;
    }
    if (!((f->port0[0] | (f->ports > 1 ? f->port0[1] : 0)) & PORT_ENABLED)) {
        f->refused = "its port is not enabled any more";
        return;
    }
    /* ASE may be changed only while ASS agrees with it: a controller whose schedule does not go off needs (b) at once. */
    if (f->todo == FAST_LIGHT) {
        fast_stop(f);
        fast_reset(f);
    } else if (f->todo != FAST_LIST || fast_list(f) != 0) {
        fast_halt(f);
    }
after:
    for (i = 0; i < f->ports; i++)
        f->port1[i] = EHCI_RD(r, op + PORTSC + i);
    f->cmd1 = EHCI_RD(r, op + USBCMD);
    f->sts1 = EHCI_RD(r, op + USBSTS);
    f->held_us = (unsigned)(cp_cycles_diff(FAST_NS(), t0) / 1000u);
}

static void *fast_main(void *arg)
{
    struct fast *f = arg;
    struct sched_param sp;
    volatile char room[2048];
    int policy = 0;
    unsigned i;
    memset(&sp, 0, sizeof(sp));
    for (i = 0; i < sizeof(room); i += 256)          /* the stack is there before the section */
        room[i] = 0;
    (void)FAST_NS();                                 /* and the clock is set up */
    if (pthread_getschedparam(pthread_self(), &policy, &sp) == 0)
        f->prio = sp.sched_priority;
    if (policy != SCHED_FIFO || f->prio < FAST_PRIO)
        f->refused = "the thread's priority was not raised";
    else
        fast_section(f);
    return NULL;
}

/* The section in its thread. 0, or pthread_create()'s error. */
static int fast_thread(struct fast *f, int todo)
{
    pthread_attr_t a;
    struct sched_param sp;
    pthread_t id;
    int rc;
    f->todo = todo;
    f->refused = NULL;
    memset(&sp, 0, sizeof(sp));
    sp.sched_priority = FAST_PRIO;
    pthread_attr_init(&a);
    pthread_attr_setinheritsched(&a, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&a, SCHED_FIFO);
    pthread_attr_setschedparam(&a, &sp);
    rc = pthread_create(&id, &a, fast_main, f);
    pthread_attr_destroy(&a);
    if (rc == 0)
        pthread_join(id, NULL);
    return rc;
}

/* Runs the section; again while an interrupt waits for io-usb, and until a light reset has ended. */
static void fast_run(struct fast *f, int todo)
{
    int i;
    for (i = 0; i < FAST_TRIES; i++) {
        if (i)
            sleep_ms(2);
        f->pending = f->did = f->unfinished = 0;
        f->ass_off_us = f->ass_on_us = f->halt_us = f->reset_us = f->run_us = -1;
        f->gap_us = f->held_us = 0;
        f->cleared = 0;
        if (fast_thread(f, todo) != 0) {
            f->refused = "no thread at that priority";
            return;
        }
        if (!f->pending)
            break;
    }
    for (i = 1; f->unfinished; i++) {
        sleep_ms(10);
        if (i >= FAST_RESET_LOOKS)
            f->unfinished = 2;
        if (fast_thread(f, FAST_FINISH) != 0 || f->refused) {
            f->refused = NULL;           /* it must not stay stopped: then without the priority */
            f->todo = FAST_FINISH;
            fast_section(f);
        }
    }
}

/* Where the list stands (twice the same, 5 ms apart) and the token there. 0, or -1: it moves, or cannot be read. */
static int fast_stands(struct fast *f)
{
    uint32_t a = EHCI_RD(f->r, f->op + ASYNCLISTADDR) & ~0x1fu, q[7], q1[7];
    if (read_ram(a, q, 7) != 0)
        return -1;
    sleep_ms(5);
    if ((EHCI_RD(f->r, f->op + ASYNCLISTADDR) & ~0x1fu) != a || read_ram(a, q1, 7) != 0 || q1[6] != q[6])
        return -1;
    f->at = a;
    f->tok = q[6];
    return 0;
}

/* Does the queue qh still wait for its ready transfer td? */
static int still_waiting(uint32_t qh, uint32_t td)
{
    uint32_t q[7], t[3];
    return read_ram(qh, q, 7) == 0 && !(q[6] & 0xc0) && q[4] == td && read_ram(td & ~0x1fu, t, 3) == 0 &&
           (t[2] & 0x80);
}

/* The time after a step: was the ready transfer taken up, has data moved, and what did the phone's port do? */
struct watch {
    int taken, ms;                       /* taken up after that many ms, -1: not; how long it was watched */
    int moved;                           /* as cp_ehci_fast_unwedge()'s moved says at the end */
    unsigned port, n, reads;             /* which port; values kept; how often it was read */
    struct {
        uint32_t v;
        int ms;
    } at[WATCH_PORTS];
};

static void fast_watch(const struct fast *f, uint32_t qh, uint32_t td, int (*moved)(void *), void *user, struct watch *w)
{
    uint64_t t0 = FAST_NS();
    memset(w, 0, sizeof(*w));
    w->taken = -1;
    w->port = f->ports > 1 && !(f->port0[0] & PORT_CONNECTED);
    for (;;) {
        uint32_t v = EHCI_RD(f->r, f->op + PORTSC + w->port);
        w->ms = (int)(cp_cycles_diff(FAST_NS(), t0) / 1000000u);
        w->reads++;
        if ((!w->n || w->at[w->n - 1].v != v) && w->n < WATCH_PORTS) {
            w->at[w->n].v = v;
            w->at[w->n++].ms = w->ms;
        }
        if (w->taken < 0 && !still_waiting(qh, td))
            w->taken = w->ms;
        if ((w->moved = moved ? moved(user) : 0) != 0 || w->ms >= WATCH_MS ||
            (w->taken < 0 && w->ms >= FAST_MOVE_MS) || w->reads > WATCH_MS)
            return;
        sleep_ms(5);
    }
}

static void fast_log(const struct fast *f, const struct watch *w)
{
    char how[340] = "", port[WATCH_PORTS * 17 + 1] = "";
    unsigned i, at = 0;
    if (f->refused) {
        cp_hangrec(CP_LOG_WARN, TAG, "EHCI: left alone, %s (USBCMD %08x USBSTS %08x USBINTR %08x, priority %d)%s", f->refused,
                   (unsigned)f->cmd, (unsigned)f->sts, (unsigned)f->intr, f->prio, w->taken >= 0 ? ": it runs again" : "");
        return;
    }
    if (f->did & (FAST_HALT | FAST_LIGHT))
        snprintf(how, sizeof(how), "%s%s, no SOFs for %u us at most (halted after %d, reset %d, running %d us), "
                 "USBSTS %08x then, CONFIGFLAG %x/%x, FRINDEX %04x, async list from %08x, cleared %x",
                 f->did & FAST_LIST ? "async schedule did not go off in its time; " : "",
                 !(f->did & FAST_LIGHT) ? "step 2, halted and started" :
                 f->did & FAST_HALT ? "step 2, did not halt: light reset" : "step 3, light reset", f->gap_us, f->halt_us,
                 f->reset_us, f->run_us, (unsigned)f->sts_reset, (unsigned)f->config, (unsigned)f->config1,
                 (unsigned)f->frindex, (unsigned)f->head, (unsigned)f->cleared);
    else
        snprintf(how, sizeof(how), "step 1, async schedule off (ASS after %d us), list from %08x, and on (%d us)",
                 f->ass_off_us, (unsigned)f->head, f->ass_on_us);
    cp_hangrec(CP_LOG_WARN, TAG, "EHCI: %s; %u us in all at priority %d; ports %08x %08x -> %08x %08x, USBCMD %08x -> %08x, "
                                 "USBSTS %08x -> %08x", how, f->held_us, f->prio, (unsigned)f->port0[0],
               (unsigned)f->port0[1], (unsigned)f->port1[0], (unsigned)f->port1[1], (unsigned)f->cmd,
               (unsigned)f->cmd1, (unsigned)f->sts, (unsigned)f->sts1);
    for (i = 0; i < w->n; i++)
        at += (unsigned)snprintf(port + at, sizeof(port) - at, " %08x@%d", (unsigned)w->at[i].v, w->at[i].ms);
    cp_hangrec(CP_LOG_WARN, TAG, "EHCI: %s; port %u in %d ms after it, %u reads, changes (value@ms):%s",
               w->moved > 0 ? "DATA MOVES" : w->moved < 0 ? "the iPhone is gone or a transfer ended with an error" :
               w->taken >= 0 ? "it runs again, no data yet" : "STILL STUCK", w->port, w->ms, w->reads, port);
}

int cp_ehci_fast_unwedge(int (*moved)(void *user), void *user)
{
    struct fast f;
    struct watch w;
    volatile uint32_t *page = NULL;
    uint32_t qh = 0, td = 0, at, q[7];
    int pci, i, step, rc = -1;
    memset(&f, 0, sizeof(f));
    if (!(f.r = ehci_open(&pci, &f.op)))
        return -1;
    f.ports = ehci_ports(f.r) > 2 ? 2 : ehci_ports(f.r);
    if (!cp_cycles_valid()) {
        cp_hangrec(CP_LOG_WARN, TAG, "EHCI: left alone, no clock fine enough");
        goto out;
    }
    if (!waiting_queue(f.r, f.op, &qh, &td)) {
        cp_hangrec(CP_LOG_WARN, TAG, "EHCI: runs again by itself");
        rc = 1;
        goto out;
    }
    at = EHCI_RD(f.r, f.op + ASYNCLISTADDR) & ~0x1fu;
    for (i = 0; i < 24 && !f.head && read_ram(at, q, 7) == 0 && !(q[0] & 1); i++) {
        if (q[1] & 0x8000)
            f.head = at;
        at = q[0] & ~0x1fu;
    }
    if (!f.head) {
        cp_hangrec(CP_LOG_WARN, TAG, "EHCI: left alone, its list has no head");
        goto out;
    }
    for (step = FAST_LIST; step <= FAST_LAST; step <<= 1) {
        int m = moved ? moved(user) : 0;
        if (m) {
            cp_hangrec(CP_LOG_WARN, TAG, "EHCI: no %sstep, %s", rc < 0 ? "" : "further ",
                       m > 0 ? "data moves" : "the iPhone is gone or a transfer ended with an error");
            if (m > 0)
                rc = 1;
            break;
        }
        if (fast_stands(&f) != 0) {
            if (!still_waiting(qh, td))
                rc = 1;
            cp_hangrec(CP_LOG_WARN, TAG, "EHCI: left alone, the list %s", rc == 1 ? "moves again" : "moves, not that queue, or "
                                                                                          "cannot be read");
            break;
        }
        page = (volatile uint32_t *)mmap_device_memory(NULL, 0x1000, PROT_READ | PROT_NOCACHE, 0, f.at & ~0xfffu);
        if ((void *)page == MAP_FAILED)
            break;
        f.token = page + (f.at & 0xfff) / 4 + 6;
        fast_run(&f, step);
        munmap_device_memory((void *)page, 0x1000);
        fast_watch(&f, qh, td, moved, user, &w);
        fast_log(&f, &w);
        if (w.taken >= 0 || w.moved > 0)
            rc = 1;                      /* also if nothing was done here: then something else got it going */
        else if (!f.refused)
            rc = 0;
        if (w.moved || f.refused || (f.did & FAST_LIGHT))
            break;
        if (rc == 1) {                   /* it took that one up, but no data came: has it stopped again? Whatever stuck_early()
                                          * finds this does, too, and also a stop before a bulk IN has got anything */
            if (!stuck_loose(f.r, f.op, &qh, &td))
                break;
            cp_hangrec(CP_LOG_WARN, TAG, "EHCI: it has stopped again");
            rc = 0;
        }
        if (f.did & FAST_HALT)
            step = FAST_HALT;            /* the first step went on to it */
    }
out:
    ehci_close(f.r, pci);
    return rc;
}

int cp_ehci_connected(void)
{
    volatile uint32_t *r;
    unsigned op = 0, i;
    int pci, found = 0;
    if (!(r = ehci_open(&pci, &op)))
        return -1;
    for (i = 0; i < ehci_ports(r); i++) {
        uint32_t v = r[op + PORTSC + i];
        if ((v & PORT_CONNECTED) && !(v & PORT_OWNER))
            found = 1;
    }
    ehci_close(r, pci);
    return found;
}

int cp_ehci_port_owned(void)
{
    volatile uint32_t *r;
    unsigned op = 0, i;
    int pci, owned = 0;
    if (!(r = ehci_open(&pci, &op)))
        return -1;
    for (i = 0; i < ehci_ports(r); i++)
        if (r[op + PORTSC + i] & PORT_OWNER)
            owned = 1;
    ehci_close(r, pci);
    return owned;
}

/* only: the port, -1: every one with something on it. */
static int port_cycle(int off_ms, int only)
{
    volatile uint32_t *r;
    unsigned op = 0, i, t, cut = 0;
    int pci, rc = -1;
    if (!(r = ehci_open(&pci, &op)))
        return -1;
    if (!(r[1] & HCS_PPC)) {
        LOGW(TAG, "EHCI: this controller does not switch port power (HCSPARAMS %08x)", (unsigned)r[1]);
        ehci_close(r, pci);
        return -1;
    }
    for (i = 0; i < ehci_ports(r); i++) {
        uint32_t v = r[op + PORTSC + i];
        if ((v & PORT_CONNECTED) && !(v & PORT_OWNER) && (only < 0 || (unsigned)only == i)) {
            r[op + PORTSC + i] = v & ~(PORT_CHANGES | PORT_POWER);
            cut |= 1u << i;
        }
    }
    if (!cut)
        LOGW(TAG, "EHCI: nothing connected to switch off");
    else
        sleep_ms(off_ms);
    for (i = 0; i < ehci_ports(r); i++) {
        volatile uint32_t *port = &r[op + PORTSC + i];
        uint32_t off = *port;
        if (!(cut & 1u << i))
            continue;
        /* io-usb may write the register back as it read it: make sure the power stays on. */
        for (t = 0; t < 5; t++) {
            uint32_t v = *port;
            if (!(v & PORT_POWER))
                *port = (v & ~PORT_CHANGES) | PORT_POWER;
            sleep_ms(20);
        }
        LOGI(TAG, "EHCI port %u: %08x while off, %08x on again", i, (unsigned)off, (unsigned)*port);
        if (!(off & PORT_POWER) && (*port & PORT_POWER))
            rc = 0;
    }
    ehci_close(r, pci);
    return rc;
}

int cp_ehci_port_cycle(int off_ms)
{
    return port_cycle(off_ms, -1);
}

int cp_ehci_port_cycle_one(int port, int off_ms)
{
    return port < 0 ? -1 : port_cycle(off_ms, port);
}

/* ---------------- the phone's port for the companion controller ----------------
 *
 * EHCI 1.0, 4.2: with Port Owner set, the port belongs to an OHCI companion, and what is on it comes back there at full
 * speed. Only a disabled port can be given away. io-usb runs both drivers. Its EHCI port thread (every 100 ms) takes a port
 * back that has Port Owner set, no connection and an unanswered connect change (ehci_check_port_status), so such a
 * change is answered here at once. The controller itself takes the port back when the device is unplugged. */
#ifndef PORT_RD                          /* the host tests put a controller here */
#define PORT_RD(p) (*(p))
#define PORT_WR(p, v) (*(p) = (v))
#endif
#define OWNER_TRIES 5
#define OWNER_WATCH_MS 300
#define OHCI_CONTROL (0x04 / 4)          /* registers, as words */
#define OHCI_INTR (0x10 / 4)
#define OHCI_RH_A (0x48 / 4)
#define OHCI_RH_PORT (0x54 / 4)
#define OHCI_OPERATIONAL 0x80u           /* HcControl's HCFS: 0xc0 */
#define OHCI_MIE 0x80000000u
#define OHCI_NPS 0x200u                  /* HcRhDescriptorA: ports always powered */
#define OHCI_PPS 0x100u                  /* HcRhPortStatus: port power, also written to switch it on */

static void companion_mark(int port)
{
    FILE *f;
    if (port < 0) {
        (void)unlink(CPL_USBFS_RAM);
    } else if ((f = fopen(CPL_USBFS_RAM, "w")) != NULL) {
        fprintf(f, "%d\n", port);
        fclose(f);
    }
}

int cp_ehci_companion_left(void)
{
    FILE *f = fopen(CPL_USBFS_RAM, "r");
    int port = -1;
    if (!f)
        return -1;
    if (fscanf(f, "%d", &port) != 1 || port < 0 || port > 3)
        port = -1;
    fclose(f);
    if (port < 0)
        companion_mark(-1);
    return port;
}

/* Which companion (0, 1) an EHCI port goes to, and which of its ports it is there: 0, or -1. */
static int companion_of(volatile uint32_t *r, unsigned port, unsigned *hc, unsigned *hc_port)
{
    unsigned n_cc = r[1] >> 12 & 0xf, n_pcc = r[1] >> 8 & 0xf, i;
    if (!n_cc || !n_pcc)
        return -1;
    if (r[1] & 0x80) {                   /* HCSP-PORTROUTE says so, 4 bits a port */
        *hc = r[3] >> 4 * port & 0xf;
        for (*hc_port = 0, i = 0; i < port; i++)
            *hc_port += (r[3] >> 4 * i & 0xf) == *hc;
    } else {
        *hc = port / n_pcc;
        *hc_port = port % n_pcc;
    }
    return *hc < n_cc && *hc < 2 && *hc_port < n_pcc ? 0 : -1;
}

/* Under g_look: the companion's registers if a driver runs it (it is in operation, with interrupts, and may use the
 * bus), else NULL with the reason. hc_unmap() after it. */
static volatile uint32_t *companion_map(unsigned hc, const char **why)
{
    struct hc_at a;
    volatile uint32_t *r;
    if (hc_find(&kHc[hc], &a) != 0 || !(a.cmd & PCI_CMD_MASTER) || !(r = hc_map(&a))) {
        *why = "its companion controller is not set up";
        return NULL;
    }
    if ((r[OHCI_CONTROL] & 0xc0) != OHCI_OPERATIONAL || !(r[OHCI_INTR] & OHCI_MIE)) {
        *why = "no driver runs its companion controller";
        hc_unmap(r);
        return NULL;
    }
    return r;
}

int cp_ehci_to_companion(int *port_out)
{
    volatile uint32_t *r, *o = NULL, *port;
    const char *why = NULL;
    unsigned op = 0, i, n, hc = 0, hc_port = 0, used = 0, t, answered = 0;
    uint32_t v, was, last;
    int pci, at = -1, given = 0, tries, cycle = 0;
    if (!(r = ehci_open(&pci, &op)))
        return -1;
    n = ehci_ports(r);
    for (i = 0; i < n; i++) {
        v = r[op + PORTSC + i];
        if (v & (PORT_CONNECTED | PORT_OWNER))
            used++;
        if ((v & (PORT_CONNECTED | PORT_ENABLED | PORT_OWNER | PORT_SUSPENDED | PORT_RESET)) ==
            (PORT_CONNECTED | PORT_ENABLED))
            at = (int)i;
    }
    if (at < 0)
        why = "no port with a running high-speed device";
    else if (used != 1)
        why = "something is on another port, too: not sure which is the iPhone's";
    else if (r[op + CONFIGFLAG] != 1)
        why = "CONFIGFLAG is not set";
    else if (companion_of(r, (unsigned)at, &hc, &hc_port) != 0)
        why = "no companion controller for the port";
    else
        o = companion_map(hc, &why);
    if (!o) {
        LOGW(TAG, "full speed: the port is left alone: %s (HCSPARAMS %08x, PORTROUTE %08x, ports %08x %08x)", why,
             (unsigned)r[1], (unsigned)r[3], (unsigned)r[op + PORTSC], n > 1 ? (unsigned)r[op + PORTSC + 1] : 0);
        ehci_close(r, pci);
        return -1;
    }
    port = &r[op + PORTSC + at];
    was = PORT_RD(port);
    LOGI(TAG, "full speed: EHCI port %d (PORTSC %08x) goes to OHCI %u port %u (HcControl %08x, port status %08x)", at,
         (unsigned)was, hc, hc_port, (unsigned)o[OHCI_CONTROL], (unsigned)o[OHCI_RH_PORT + hc_port]);
    if (!(o[OHCI_RH_A] & OHCI_NPS) && !(o[OHCI_RH_PORT + hc_port] & OHCI_PPS)) {
        LOGI(TAG, "full speed: the OHCI port had no power: on");
        o[OHCI_RH_PORT + hc_port] = OHCI_PPS;
    }
    *port_out = at;
    companion_mark(at);                  /* first: this process may be killed at any point */
    /* Off first: an enabled port is not given away. */
    PORT_WR(port, was & ~(PORT_CHANGES | PORT_ENABLED));
    for (t = 0; t < 10 && (PORT_RD(port) & PORT_ENABLED); t++)
        sleep_ms(1);
    v = PORT_RD(port);
    LOGI(TAG, "full speed: port disabled: PORTSC %08x after %u ms", (unsigned)v, t);
    if (v & PORT_ENABLED) {
        LOGW(TAG, "full speed: the port does not go off: left alone");
        companion_mark(-1);
        hc_unmap(o);
        ehci_close(r, pci);
        return -1;
    }
    for (tries = 1; tries <= OWNER_TRIES; tries++) {
        v = PORT_RD(port);
        if (!(v & PORT_CONNECTED) || (v & PORT_ENABLED))
            break;                       /* unplugged, or io-usb was quicker */
        PORT_WR(port, (v & ~PORT_CHANGES) | PORT_OWNER);
        if ((given = (PORT_RD(port) & PORT_OWNER) != 0) != 0)
            break;
        sleep_ms(2);
    }
    last = PORT_RD(port);
    LOGI(TAG, "full speed: Port Owner %s, try %d: PORTSC %08x", given ? "set" : "NOT set", tries, (unsigned)last);
    for (t = 0; given && t < OWNER_WATCH_MS; t++) {
        v = PORT_RD(port);
        if (v != last)
            LOGI(TAG, "full speed: +%u ms: PORTSC %08x, OHCI port status %08x", t, (unsigned)v,
                 (unsigned)o[OHCI_RH_PORT + hc_port]);
        last = v;
        if (!(v & PORT_OWNER)) {
            given = 0;
            break;
        }
        if (v & PORT_CHANGES) {          /* before io-usb's EHCI side sees it and takes the port back */
            PORT_WR(port, v);
            answered++;
            last = PORT_RD(port);
        }
        sleep_ms(1);
    }
    v = PORT_RD(port);
    LOGI(TAG, "full speed: PORTSC %08x, OHCI port status %08x, %u port changes answered: %s", (unsigned)v,
         (unsigned)o[OHCI_RH_PORT + hc_port], answered, given ? "the companion has the port" : "the EHCI has the port");
    cycle = !given && (v & (PORT_CONNECTED | PORT_ENABLED | PORT_OWNER)) == PORT_CONNECTED && tries > OWNER_TRIES;
    if (!given)
        companion_mark(-1);
    hc_unmap(o);
    ehci_close(r, pci);
    if (cycle)
        (void)port_cycle(1000, at);      /* disabled, and nobody would enable it again */
    return given;
}

int cp_ehci_companion_has(int port)
{
    volatile uint32_t *r, *o;
    const char *why;
    unsigned op = 0, hc, hc_port;
    int pci, has = -1;
    if (port < 0 || !(r = ehci_open(&pci, &op)))
        return -1;
    if ((unsigned)port < ehci_ports(r)) {
        if (!(r[op + PORTSC + port] & PORT_OWNER)) {
            has = 0;
        } else {
            has = 1;
            if (companion_of(r, (unsigned)port, &hc, &hc_port) == 0 && (o = companion_map(hc, &why)) != NULL) {
                if (!(o[OHCI_RH_PORT + hc_port] & 1))
                    has = 2;
                hc_unmap(o);
            }
        }
    }
    ehci_close(r, pci);
    return has;
}

int cp_ehci_port_lost(int port)
{
    volatile uint32_t *r;
    unsigned op = 0;
    int pci, lost = -1;
    if (port < 0 || !(r = ehci_open(&pci, &op)))
        return -1;
    if ((unsigned)port < ehci_ports(r))
        lost = (PORT_RD(&r[op + PORTSC + port]) & (PORT_CONNECTED | PORT_ENABLED | PORT_OWNER | PORT_RESET)) ==
               PORT_CONNECTED;
    ehci_close(r, pci);
    return lost;
}

int cp_ehci_port_back(int port)
{
    volatile uint32_t *r, *p;
    unsigned op = 0;
    uint32_t was;
    int pci, tries = 0, off;
    if (port < 0 || !(r = ehci_open(&pci, &op)))
        return -1;
    if ((unsigned)port >= ehci_ports(r)) {
        ehci_close(r, pci);
        companion_mark(-1);
        return -1;
    }
    p = &r[op + PORTSC + port];
    was = PORT_RD(p);
    while ((PORT_RD(p) & PORT_OWNER) && tries < OWNER_TRIES) {
        if (tries++)
            sleep_ms(5);
        PORT_WR(p, PORT_RD(p) & ~(PORT_CHANGES | PORT_OWNER));
    }
    if (PORT_RD(p) & PORT_OWNER)
        LOGE(TAG, "full speed: EHCI port %d does NOT come back from the companion: PORTSC %08x -> %08x (unplugging the "
                  "iPhone gives it back)", port, (unsigned)was, (unsigned)PORT_RD(p));
    else
        LOGI(TAG, "full speed: EHCI port %d %s: PORTSC %08x -> %08x", port,
             was & PORT_OWNER ? "is the EHCI's again" : "was the EHCI's already", (unsigned)was, (unsigned)PORT_RD(p));
    /* Killed between the port's disabling and its giving away: nobody would enable it again. */
    off = (was & (PORT_CONNECTED | PORT_ENABLED | PORT_OWNER | PORT_RESET | 2u)) == PORT_CONNECTED;
    was = PORT_RD(p);
    ehci_close(r, pci);
    if (was & PORT_OWNER)
        return -1;
    companion_mark(-1);
    if (off)
        (void)port_cycle(1000, port);
    return 0;
}

/* What hc_master_off() and hc_quiet() change, as io-usb had it. 0: not read, nothing to put back. */
struct hc_was {
    uint32_t cmd, intr;
};

/* No more interrupts from the three: once io-usb is gone nobody would answer them. */
static void hc_quiet(struct hc_was was[3])
{
    struct hc_at a;
    int i;
    for (i = 0; i < 3; i++) {
        volatile uint32_t *r;
        unsigned op;
        if (hc_find(&kHc[i], &a) != 0 || !(r = hc_map(&a)))
            continue;
        if (kHc[i].device != 0x1562) {
            was[i].intr = r[0x10 / 4];                             /* HcInterruptEnable: reads as what is on */
            r[0x14 / 4] = 0x80000000u;                             /* HcInterruptDisable: all */
        } else if ((op = ehci_op(r)) != 0) {
            was[i].intr = r[op + USBINTR];
            r[op + USBINTR] = 0;
        }
        hc_unmap(r);
    }
}

/* Off: bus mastering of all three. Then, with io-usb gone, hc_reset_all(). 0 or -1. */
static int hc_master_off(struct hc_was was[3])
{
    struct hc_at a;
    int i, rc = 0;
    for (i = 0; i < 3; i++) {
        int found = hc_find(&kHc[i], &a) == 0;
        if (found)
            was[i].cmd = a.cmd;
        if (!found || hc_command(&a, a.cmd & ~PCI_CMD_MASTER) != 0) {
            LOGE(TAG, "%s: bus mastering not turned off", kHc[i].name);
            rc = -1;
        }
    }
    return rc;
}

/* Undoes both for an io-usb that goes on running. 0, or -1 if a controller could not be put back. */
static int hc_put_back(const struct hc_was was[3])
{
    struct hc_at a;
    int i, rc = 0;
    for (i = 0; i < 3; i++) {
        volatile uint32_t *r;
        unsigned op;
        int ok;
        if (!was[i].cmd)
            continue;
        ok = hc_find(&kHc[i], &a) == 0 && hc_command(&a, was[i].cmd) == 0;
        if (ok && was[i].intr) {
            a.cmd = was[i].cmd;
            if ((r = hc_map(&a)) == NULL) {
                ok = 0;
            } else {
                if (kHc[i].device != 0x1562)
                    r[0x10 / 4] = was[i].intr;
                else if ((op = ehci_op(r)) != 0)
                    r[op + USBINTR] = was[i].intr;
                else
                    ok = 0;
                hc_unmap(r);
            }
        }
        if (!ok) {
            LOGE(TAG, "%s: not put back as io-usb had it", kHc[i].name);
            rc = -1;
        }
    }
    return rc;
}

/* A reset of each, with bus mastering off: it forgets the old lists. io-usb turns bus mastering on again when it
 * attaches them (PCI_MASTER_ENABLE is in its pci_attach_device flags, 0x1fd0040). */
static int hc_reset_all(void)
{
    struct hc_at a;
    int i, t, rc = 0;
    for (i = 0; i < 3; i++) {
        volatile uint32_t *r;
        int ok = 0, found = hc_find(&kHc[i], &a) == 0;
        /* The PCI server may have switched the registers off with io-usb's end. */
        if (found && !(a.cmd & PCI_CMD_MEM) && hc_command(&a, a.cmd | PCI_CMD_MEM) == 0)
            a.cmd |= PCI_CMD_MEM;
        if (found && (r = hc_map(&a)) != NULL) {
            int ehci = kHc[i].device == 0x1562;
            unsigned reg = ehci ? (r[0] & 0xff) / 4 : 0x08 / 4;    /* USBCMD, HcCommandStatus */
            uint32_t bit = ehci ? 2 : 1;                           /* HCRESET, HCR */
            if (ehci)
                r[reg] = r[reg] & ~1u;                             /* Run/Stop off first */
            sleep_ms(5);
            r[reg] = bit;
            for (t = 0; t < 50 && (r[reg] & bit); t++)
                sleep_ms(5);
            ok = !(r[reg] & bit);
            hc_unmap(r);
        }
        if (!ok) {
            LOGE(TAG, "%s: no reset", kHc[i].name);
            rc = -1;
        }
    }
    return rc;
}

/* ---------------- io-usb ---------------- */

int cp_iousb_restartable(void)
{
    int pid = io_usb_pid();
    return pid > 0 ? iousb_check(pid) : -1;
}

int cp_iousb_stop(void)
{
    int pid = io_usb_pid(), h, rc = 0;
    struct hc_was was[3];
    if (pid < 0) {
        LOGE(TAG, "cannot look for io-usb: /proc errno %d", errno);
        return -1;
    }
    if (pid == 0)
        LOGW(TAG, "io-usb does not run");
    /* What each of its threads waits for. */
    if (pid > 0 && access(CPL_LOGS_ON, F_OK) == 0) {
        char cmd[160];
        int st, sh;
        snprintf(cmd, sizeof(cmd), "on -p 9 pidin -p %d >> " CPL_LOGDIR "/pidin_iousb.txt 2>&1", pid);
        sh = spawnl(P_NOWAIT, "/bin/ksh", "ksh", "-c", cmd, NULL);
        for (h = 0; sh > 0 && h < 40 && waitpid(sh, &st, WNOHANG) == 0; h++)
            sleep_ms(50);
    }
    if (pid > 0 && iousb_check(pid) != 0) {
        LOGE(TAG, "io-usb (pid %d) is left running: ended, USB would be dead until the CIC restarts", pid);
        return -1;
    }
    if ((h = pci_attach(0)) == -1) {
        LOGE(TAG, "pci_attach errno %d: io-usb is left as it is", errno);
        return -1;
    }
    memset(was, 0, sizeof(was));
    if (hc_master_off(was) != 0) {
        rc = -1;                         /* a controller could go on writing: io-usb stays */
    } else if (pid > 0) {
        hc_quiet(was);
        if (kill(pid, SIGKILL) != 0 && errno != ESRCH) {
            LOGE(TAG, "SIGKILL to io-usb (pid %d): errno %d", pid, errno);
            rc = -1;
        } else if (!wait_gone(pid, GONE_WAIT_MS)) {
            LOGE(TAG, "io-usb (pid %d) is not gone %d ms after SIGKILL", pid, GONE_WAIT_MS);
            rc = -2;
        }
    }
    if (rc == -1) {
        if (pid > 0 && hc_put_back(was) == 0)
            LOGW(TAG, "io-usb (pid %d) is left running, the controllers as it had them", pid);
        else
            rc = -2;
    }
    if (rc == 0) {
        if (hc_reset_all() == 0)
            LOGI(TAG, "io-usb is gone, controllers reset");
        else
            rc = -2;
    }
    pci_detach((unsigned)h);
    return rc;
}

int cp_iousb_start(void)
{
    /* First as it ran (g_cmd), then as starter.cfg's process 36 has it. */
    static char *const kPaths[] = {IO_USB, "/proc/boot/io-usb", "/usr/sbin/io-usb"};
    static char *const envp[] = {"PATH=/proc/boot:/bin:/usr/bin:/sbin:/usr/sbin", "LD_LIBRARY_PATH=" DLL_PATH, NULL};
    char *argv[] = {IO_USB, "-dohci", "pindex=0,dis_sf,pindex=1,dis_sf",
                    "-dehci", "pindex=0", NULL};
    char *ran[CMD_ARGS + 1];
    char args[400];
    struct inheritance in;
    const char *used = IO_USB;
    int fds[3], null, pid = -1, t, i;
    for (t = 0; access(CPL_IO_USB, F_OK) == 0; t++) {     /* the old one's name: a second io-usb refuses to start */
        if (t == 20) {
            LOGE(TAG, CPL_IO_USB " is still there: io-usb not started");
            return -1;
        }
        sleep_ms(100);
    }
    if ((null = open("/dev/null", O_RDWR)) < 0) {
        LOGE(TAG, "/dev/null errno %d: io-usb not started", errno);
        return -1;
    }
    fds[0] = fds[1] = fds[2] = null;     /* none of HmiMain's files */
    memset(&in, 0, sizeof(in));
    in.flags = SPAWN_EXPLICIT_SCHED | SPAWN_SETSID | SPAWN_SETSIGMASK | SPAWN_SETSIGDEF | SPAWN_NOZOMBIE;
    in.policy = SCHED_RR;
    in.param.sched_priority = 10;
    sigemptyset(&in.sigmask);
    sigfillset(&in.sigdefault);
    for (i = 0; i < g_cmd.argc; i++)
        ran[i] = g_cmd.arg[i];
    ran[g_cmd.argc] = NULL;
    cmd_text(&g_cmd, args, sizeof(args));
    for (i = g_cmd.pid ? -1 : 0; i < (int)(sizeof(kPaths) / sizeof(kPaths[0])); i++) {
        used = i < 0 ? g_cmd.path : kPaths[i];
        argv[0] = (char *)used;
        pid = spawn(used, 3, fds, &in, i < 0 ? ran : argv, envp);
        if (pid != -1)
            break;
        LOGE(TAG, "spawn %s%s: errno %d", used, i < 0 ? args : " with the starter's arguments", errno);
    }
    close(null);
    if (pid == -1)
        return -1;
    for (t = 0; t < 80; t++) {
        if (access(CPL_IO_USB, F_OK) == 0) {
            LOGI(TAG, "io-usb started (%s, pid %d), up after %d ms", used, pid, t * 100);
            return 0;
        }
        sleep_ms(100);
    }
    LOGE(TAG, "io-usb (pid %d) did not come up in 8 s", pid);
    return -1;
}

#else /* !__QNXNTO__ */

void cp_ehci_log(const char *when)
{
    (void)when;
}

void cp_ehci_log_ports(const char *when)
{
    (void)when;
}

void cp_ehci_log_chip(const char *when)
{
    (void)when;
}

void cp_ehci_log_queues(int quick)
{
    (void)quick;
}

int cp_ehci_fast_unwedge(int (*moved)(void *user), void *user)
{
    (void)moved;
    (void)user;
    return -1;
}

void cp_ehci_pci_stock(void)
{
}

int cp_ehci_connected(void)
{
    return -1;
}

int cp_ehci_port_owned(void)
{
    return -1;
}

int cp_ehci_port_cycle(int off_ms)
{
    (void)off_ms;
    return -1;
}

int cp_ehci_port_cycle_one(int port, int off_ms)
{
    (void)port;
    (void)off_ms;
    return -1;
}

int cp_ehci_to_companion(int *port)
{
    (void)port;
    return -1;
}

int cp_ehci_companion_has(int port)
{
    (void)port;
    return -1;
}

int cp_ehci_port_lost(int port)
{
    (void)port;
    return -1;
}

int cp_ehci_port_back(int port)
{
    (void)port;
    return -1;
}

int cp_ehci_companion_left(void)
{
    return -1;
}

int cp_ehci_async_stuck(int early)
{
    (void)early;
    return -1;
}

int cp_iousb_restartable(void)
{
    return -1;
}

int cp_iousb_stop(void)
{
    LOGE(TAG, "not the CIC: no io-usb");
    return -1;
}

int cp_iousb_start(void)
{
    return -1;
}

#endif
