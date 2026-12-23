/* See usb_hangrec.h. */
#include "usb_hangrec.h"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sched.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "cpl_paths.h"

#ifndef CP_HANGREC_DIR                   /* the host tests set their own */
#define CP_HANGREC_DIR CPL_LOGDIR
#endif
#define FILE_NOW CP_HANGREC_DIR "/usbhang.log"
#define FILE_OLD CP_HANGREC_DIR "/usbhang.old"
#define REC_PRIO 10                      /* as the log's writer: below the receive threads */

struct rec {
    size_t len;
    char text[CP_HANGREC_MAX];
};

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;       /* g_rec; never held over the disk */
static struct rec *g_rec;
static pthread_mutex_t g_file_lock = PTHREAD_MUTEX_INITIALIZER;  /* one record at a time (the writing threads only) */

/* One line, under g_lock. */
static void add(struct rec *r, const char *s)
{
    size_t n = strlen(s), room = sizeof(r->text) - 1 - r->len;
    if (!room)
        return;
    if (n > room - 1)
        n = room - 1;
    memcpy(r->text + r->len, s, n);
    r->len += n;
    r->text[r->len++] = '\n';
}

void cp_hangrec_open(void)
{
    char head[120], date[32] = "";
    time_t t = time(NULL);
    struct tm tm;
    pthread_mutex_lock(&g_lock);
    if (!g_rec && (g_rec = malloc(sizeof(*g_rec))) != NULL) {
        g_rec->len = 0;
        if (localtime_r(&t, &tm))
            strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", &tm);
        snprintf(head, sizeof(head), "=== USB hang, %s (the CIC's clock), CarPlay " CPL_VERSION " ===", date);
        add(g_rec, head);
    }
    pthread_mutex_unlock(&g_lock);
}

void cp_hangrec(enum cp_log_level level, const char *tag, const char *fmt, ...)
{
    char line[720];
    struct timespec ts;
    va_list ap;
    int n;
    if (!CP_LOG_ON(level) && !g_rec)
        return;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    n = snprintf(line, sizeof(line), "%6ld.%03ld ", (long)ts.tv_sec, ts.tv_nsec / 1000000L);
    va_start(ap, fmt);
    vsnprintf(line + n, sizeof(line) - (size_t)n, fmt, ap);
    va_end(ap);
    cp_log(level, tag, "%s", line + n);
    pthread_mutex_lock(&g_lock);
    if (g_rec)
        add(g_rec, line);
    pthread_mutex_unlock(&g_lock);
}

static void *write_main(void *arg)
{
    struct rec *r = arg;
    struct stat st;
    size_t done = 0;
    int fd;
    pthread_mutex_lock(&g_file_lock);
    mkdir(CP_HANGREC_DIR, 0755);         /* with logging never on it is not there yet */
    if (stat(FILE_NOW, &st) == 0 && (size_t)st.st_size + r->len > CP_HANGREC_FILE_MAX &&
        rename(FILE_NOW, FILE_OLD) != 0)
        unlink(FILE_NOW);                /* the cap holds in any case */
    fd = open(FILE_NOW, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd >= 0) {
        while (done < r->len) {
            ssize_t k = write(fd, r->text + done, r->len - done);
            if (k > 0)
                done += (size_t)k;
            else if (k == 0 || errno != EINTR)
                break;
        }
        fsync(fd);                       /* the CIC may be switched off or restarted right after a hang */
        close(fd);
    }
    pthread_mutex_unlock(&g_file_lock);
    free(r);
    return NULL;
}

void cp_hangrec_close(void)
{
    struct rec *r;
    struct sched_param sp;
    pthread_attr_t a;
    pthread_t t;
    int rc;
    pthread_mutex_lock(&g_lock);
    r = g_rec;
    g_rec = NULL;
    pthread_mutex_unlock(&g_lock);
    if (!r)
        return;
    memset(&sp, 0, sizeof(sp));
    sp.sched_priority = REC_PRIO;
    pthread_attr_init(&a);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    pthread_attr_setinheritsched(&a, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&a, SCHED_RR);
    pthread_attr_setschedparam(&a, &sp);
    rc = pthread_create(&t, &a, write_main, r);
    if (rc != 0) {
        pthread_attr_setinheritsched(&a, PTHREAD_INHERIT_SCHED);
        rc = pthread_create(&t, &a, write_main, r);
    }
    pthread_attr_destroy(&a);
    if (rc != 0)
        free(r);                         /* lost rather than written by a transfer thread */
}
