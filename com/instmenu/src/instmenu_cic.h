/* instmenu_cic.h: what instmenu reads and changes on the CIC, host-testable.
 *
 * - Whether the CIC supports the plugins: BMW's own /opt/bin/codingtool reads REMOTE_HMI (HmiMain loads plugins only
 *   with it aktiv). Read only: nothing here writes the coding.
 * - CarPlay's settings the Config menu changes: Auto-open (autostart.off), the drive side and the disconnect delay
 *   (settings.txt, the same file CarPlay's own Settings pages write: cpl/src/common/cpl_settings_text.h). With CarPlay
 *   on the CIC: in /mnt/hbdebug/cpl, which an install leaves alone. Not on the CIC yet: in the stick's CPLSET/, which
 *   CarPlay's first install puts on the CIC (cpl_first_settings in cpl/installer/cpl_install.sh), in its one restart.
 * - Clear paired phones: CarPlay's pairing files in /mnt/hbdebug/cpl/state removed (im_pairing_clear). */
#ifndef INSTMENU_CIC_H
#define INSTMENU_CIC_H

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "instmenu_text.h"
#include "../../../cpl/src/common/cpl_settings_text.h"

typedef struct {
    const char *codingtool_path; /* e.g. "/opt/bin/codingtool" */
    const char *cpl_dir;         /* e.g. "/mnt/hbdebug/cpl" */
    const char *stick_cplset;    /* e.g. "/fs/usb0/CPLSET" */
    FILE *(*popen_fn)(const char *cmd, const char *mode);
    int (*pclose_fn)(FILE *f);
    void (*log_fn)(void *ctx, const char *msg);
    void *ctx;
} im_cic_env;

typedef struct {
    int on_cic;      /* cpl_dir exists as a directory: the states below are the CIC's, else the stick's CPLSET/ */
    int autoopen_on; /* neither autostart.off nor autostart.run there (the stick: no autostart.off) */
    int rhd;         /* drive=1 (CarPlay tells the phone right-hand drive); else LHD */
    int off_delay;   /* offdelay_s: seconds from the car switched off to CarPlay's disconnect (IM_OFF_DELAY_*) */
} im_cpl_info;

/* CarPlay's disconnect delay after the car is switched off, read by CarPlay at each Connect: whole seconds, 0 to
 * IM_OFF_DELAY_MAX in steps of IM_OFF_DELAY_STEP (as in cpl_settings_text.h). */
#define IM_OFF_DELAY_STEP 5
#define IM_OFF_DELAY_MAX 30

static void im_cic_log(const im_cic_env *env, const char *fmt, ...) {
    char buf[256];
    va_list ap;
    if (!env || !env->log_fn) return;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    env->log_fn(env->ctx, buf);
}

/* ---- REMOTE_HMI, as codingtool reads it ---- */

/* IM_SUPPORT_UPDATE: the HmiMain build cannot load plugins at all (set by the menu, not codingtool). */
enum { IM_SUPPORT_UNKNOWN = -1, IM_SUPPORT_NO = 0, IM_SUPPORT_YES = 1, IM_SUPPORT_UPDATE = 2 };

/* IM_SUPPORT_YES when codingtool reads REMOTE_HMI aktiv, IM_SUPPORT_NO when it reads another value, IM_SUPPORT_UNKNOWN
 * when there is no codingtool or its answer is not the one line it prints ("codingtool set  gHMI fREMOTE_HMI vAKTIV
 * # 0x1"). */
static int im_remote_hmi_support(const im_cic_env *env) {
    char cmd[300], line[160], first[160], value[64], code[32], extra;
    FILE *p;
    int lines = 0, rc;
    if (!env->codingtool_path || !env->popen_fn || !env->pclose_fn) return IM_SUPPORT_UNKNOWN;
    if (access(env->codingtool_path, X_OK) != 0) {
        im_cic_log(env, "support: no codingtool at %s (errno %d)", env->codingtool_path, errno);
        return IM_SUPPORT_UNKNOWN;
    }
    if (snprintf(cmd, sizeof cmd, "%s get gHMI fREMOTE_HMI", env->codingtool_path) >= (int)sizeof cmd)
        return IM_SUPPORT_UNKNOWN;
    if (!(p = env->popen_fn(cmd, "r"))) {
        im_cic_log(env, "support: codingtool popen errno %d", errno);
        return IM_SUPPORT_UNKNOWN;
    }
    first[0] = 0;
    while (fgets(line, sizeof line, p)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0]) continue;
        if (!lines++) memcpy(first, line, sizeof first);
        im_cic_log(env, "support: codingtool: %s", line);
    }
    rc = env->pclose_fn(p);
    if (rc != 0) {
        im_cic_log(env, "support: codingtool exit %d", rc);
        return IM_SUPPORT_UNKNOWN;
    }
    if (lines != 1 || sscanf(first, " codingtool set gHMI fREMOTE_HMI %63s # %31s %c", value, code, &extra) != 2) {
        im_cic_log(env, "support: codingtool gave %d lines, not one REMOTE_HMI value", lines);
        return IM_SUPPORT_UNKNOWN;
    }
    return strcmp(value, "vAKTIV") ? IM_SUPPORT_NO : IM_SUPPORT_YES;
}

/* The text after the version on the main menu. */
static const char *im_support_text(int support) {
    return support == IM_SUPPORT_YES      ? T_SUPPORT_YES
           : support == IM_SUPPORT_NO     ? T_SUPPORT_NO
           : support == IM_SUPPORT_UPDATE ? T_SUPPORT_UPDATE
                                          : T_SUPPORT_UNKNOWN;
}

/* ---- CarPlay's switch files ---- */

/* CarPlay is on the CIC: its folder on the hard disk is there. */
static int im_cpl_on_cic(const im_cic_env *env) {
    struct stat st;
    return env->cpl_dir && stat(env->cpl_dir, &st) == 0 && S_ISDIR(st.st_mode);
}

static int im_file_there(const char *dir, const char *name) {
    char path[256];
    return dir && snprintf(path, sizeof path, "%s/%s", dir, name) < (int)sizeof path && access(path, F_OK) == 0;
}

/* A text file whole, 0-terminated: its length, -1 not there, -2 not readable or longer than cap - 1. */
static int im_read_text(const char *path, char *out, size_t cap) {
    size_t n = 0;
    int fd = open(path, O_RDONLY), r;
    out[0] = 0;
    if (fd < 0) return errno == ENOENT ? -1 : -2;
    while (n < cap && (r = (int)read(fd, out + n, cap - n)) != 0) {
        if (r < 0) { close(fd); out[0] = 0; return -2; }
        n += (size_t)r;
    }
    close(fd);
    if (n >= cap) { out[0] = 0; return -2; }
    out[n] = 0;
    return (int)n;
}

/* A setting as CarPlay reads it: <dir>/settings.txt, else the file it had to itself before (CarPlay takes that over at
 * its next start), else the default. */
static int im_setting(const char *dir, int key, const char *old_file) {
    static char text[CPL_SET_TEXT_MAX];
    char path[256];
    const char *v, *next;
    unsigned n;
    if (!dir) return kCplSetDefs[key].def;
    if (snprintf(path, sizeof path, "%s/settings.txt", dir) < (int)sizeof path) {
        im_read_text(path, text, sizeof text);
        if (cpls_find(text, kCplSetDefs[key].key, &v, &n, &next)) return cpls_value(text, key);
    }
    if (snprintf(path, sizeof path, "%s/%s", dir, old_file) < (int)sizeof path && im_read_text(path, text, 32) > 0) {
        int r;
        v = text;
        while (cpls_blank(*v) || *v == '\n') v++;
        n = cpls_len(v);
        while (n && (cpls_blank(v[n - 1]) || v[n - 1] == '\n')) n--;
        r = cpls_check(key, v, n);
        if (r >= 0) return r;
    }
    return kCplSetDefs[key].def;
}
static int im_drive_rhd(const char *dir) { return im_setting(dir, CPL_SET_DRIVE, "drive.txt"); }
static int im_off_delay(const char *dir) { return im_setting(dir, CPL_SET_OFF_DELAY, "offdelay.txt"); }

static void im_cpl_read_info(const im_cic_env *env, im_cpl_info *info) {
    const char *dir;
    memset(info, 0, sizeof *info);
    info->on_cic = im_cpl_on_cic(env);
    dir = info->on_cic ? env->cpl_dir : env->stick_cplset;
    info->rhd = im_drive_rhd(dir);
    info->off_delay = im_off_delay(dir);
    /* autostart.run: CarPlay's mark of an automatic start under way, on the CIC only */
    info->autoopen_on = !im_file_there(dir, "autostart.off") && !(info->on_cic && im_file_there(dir, "autostart.run"));
}

static int im_cic_touch_file(const char *path) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    int ok;
    if (fd < 0) return -1;
    ok = (fsync(fd) == 0);
    if (close(fd) != 0 || !ok) return -1;
    return 0;
}

/* CarPlay not on the CIC yet: the stick's CPLSET/<file> alone (on: the file there), which CarPlay's install puts on
 * the CIC. 0, or -1 with the error. */
static int im_cplset_set(const im_cic_env *env, const char *file, int on, const char *write_failed,
                         const char *remove_failed, const char **err_code, const char **err_why) {
    static char why[96];
    char path[256];
    if (snprintf(path, sizeof path, "%s/%s", env->stick_cplset, file) >= (int)sizeof path) {
        *err_code = write_failed;
        *err_why = T_PATH_TOO_LONG;
        return -1;
    }
    if (on) {
        if (mkdir(env->stick_cplset, 0777) != 0 && errno != EEXIST) {
            im_cic_log(env, "%s: mkdir %s failed errno %d", file, env->stick_cplset, errno);
            *err_code = write_failed;
            *err_why = T_NO_CPLSET;
            return -1;
        }
        if (im_cic_touch_file(path) != 0) {
            im_cic_log(env, "%s: create %s failed errno %d", file, path, errno);
            snprintf(why, sizeof why, T_CREATE_ON_STICK, file);
            *err_code = write_failed;
            *err_why = why;
            return -1;
        }
    } else if (unlink(path) != 0 && errno != ENOENT) {
        im_cic_log(env, "%s: unlink %s failed errno %d", file, path, errno);
        snprintf(why, sizeof why, T_REMOVE_ON_STICK, file);
        *err_code = remove_failed;
        *err_why = why;
        return -1;
    }
    im_cic_log(env, "%s: %s %s, the stick only (CarPlay not on the CIC: its install takes it)", file,
               on ? "created" : "removed", path);
    return 0;
}

/* One key of settings.txt, everything else in it kept: on the CIC, or in the stick's CPLSET/ while CarPlay is not on
 * the CIC. Written beside the old file and renamed. 0, or -1 with *err_why. */
static int im_setting_set(const im_cic_env *env, int key, int value, const char **err_why) {
    static char text[CPL_SET_TEXT_MAX], out[CPL_SET_TEXT_MAX], why[96];
    char path[256], tmp[260];
    int on_cic = im_cpl_on_cic(env), fd, ok, n;
    size_t len;

    snprintf(why, sizeof why, on_cic ? T_WRITE_ON_CIC : T_WRITE_ON_STICK, "settings.txt");
    *err_why = why;
    if (snprintf(path, sizeof path, "%s/settings.txt", on_cic ? env->cpl_dir : env->stick_cplset) >= (int)sizeof path) {
        *err_why = T_PATH_TOO_LONG;
        return -1;
    }
    snprintf(tmp, sizeof tmp, "%s.new", path);
    if (!on_cic && mkdir(env->stick_cplset, 0777) != 0 && errno != EEXIST) {
        im_cic_log(env, "settings.txt: mkdir %s failed errno %d", env->stick_cplset, errno);
        *err_why = T_NO_CPLSET;
        return -1;
    }
    n = im_read_text(path, text, sizeof text);
    if (n == -2 || cpls_put_int(text, key, value, out, sizeof out) != 0) {
        im_cic_log(env, "settings.txt: %s not readable or too long, left alone", path);
        return -1;
    }
    len = strlen(out);
    if ((fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644)) < 0) {
        im_cic_log(env, "settings.txt: create %s failed errno %d", tmp, errno);
        return -1;
    }
    ok = write(fd, out, len) == (ssize_t)len && fsync(fd) == 0;
    ok = close(fd) == 0 && ok;
    if (ok && !on_cic) unlink(path); /* FAT may not rename over a file */
    if (!ok || rename(tmp, path) != 0) {
        im_cic_log(env, "settings.txt: write %s failed errno %d", path, errno);
        unlink(tmp);
        return -1;
    }
    im_cic_log(env, "settings.txt: %s=%d in %s%s", kCplSetDefs[key].key, value, path,
               on_cic ? "" : ", the stick only (CarPlay not on the CIC: its install takes it)");
    return 0;
}

/* Switch the drive side CarPlay tells the phone at its next Connect. Returns 0 (*new_rhd = 1 for RHD, 0 for LHD), or -1
 * with the error. */
static int im_drive_toggle(const im_cic_env *env, int *new_rhd, const char **err_code, const char **err_why) {
    int rhd = !im_drive_rhd(im_cpl_on_cic(env) ? env->cpl_dir : env->stick_cplset);
    *err_code = "instmenu.drive.write_failed";
    if (im_setting_set(env, CPL_SET_DRIVE, rhd, err_why) != 0) return -1;
    *err_code = *err_why = "";
    *new_rhd = rhd;
    return 0;
}

/* Set CarPlay's disconnect delay (seconds: 0 to IM_OFF_DELAY_MAX in steps of IM_OFF_DELAY_STEP). 0, or -1 with the
 * error. */
static int im_off_delay_set(const im_cic_env *env, int seconds, const char **err_code, const char **err_why) {
    *err_code = "instmenu.offdelay.write_failed";
    if (seconds < 0 || seconds > IM_OFF_DELAY_MAX || seconds % IM_OFF_DELAY_STEP) {
        *err_why = T_OFF_DELAY_BAD;
        return -1;
    }
    if (im_setting_set(env, CPL_SET_OFF_DELAY, seconds, err_why) != 0) return -1;
    *err_code = *err_why = "";
    return 0;
}

/* Toggle CarPlay auto-open (/mnt/hbdebug/cpl/autostart.off, plus clearing a stale
 * autostart.run crash marker and autostart.retry when enabling) and mirror autostart.off in
 * <stick>/CPLSET/autostart.off so the next CarPlay install keeps the chosen state. CarPlay not on the CIC yet: the
 * stick's CPLSET/autostart.off alone. Returns 0 on success (*new_state = 1 for ON, 0 for OFF), -1 on error. */
static int im_autoopen_toggle(const im_cic_env *env, int *new_state,
                              const char **err_code, const char **err_why) {
    static char why[96];
    char cic_off[256], cic_run[256], cic_retry[256], stick_off[256];
    int had_off, had_run, currently_on;

    *err_code = "";
    *err_why = "";
    if (!im_cpl_on_cic(env)) {
        currently_on = !im_file_there(env->stick_cplset, "autostart.off");
        if (im_cplset_set(env, "autostart.off", currently_on, "instmenu.autoopen.write_failed",
                          "instmenu.autoopen.remove_failed", err_code, err_why) != 0)
            return -1;
        *new_state = !currently_on;
        return 0;
    }
    if (snprintf(cic_off, sizeof cic_off, "%s/autostart.off", env->cpl_dir) >= (int)sizeof cic_off ||
        snprintf(cic_run, sizeof cic_run, "%s/autostart.run", env->cpl_dir) >= (int)sizeof cic_run ||
        snprintf(cic_retry, sizeof cic_retry, "%s/autostart.retry", env->cpl_dir) >= (int)sizeof cic_retry ||
        snprintf(stick_off, sizeof stick_off, "%s/autostart.off", env->stick_cplset) >= (int)sizeof stick_off) {
        *err_code = "instmenu.autoopen.write_failed";
        *err_why = T_PATH_TOO_LONG;
        return -1;
    }
    had_off = (access(cic_off, F_OK) == 0);
    had_run = (access(cic_run, F_OK) == 0);
    currently_on = (!had_off && !had_run);
    if (!currently_on) {
        if (unlink(cic_off) != 0 && errno != ENOENT) {
            im_cic_log(env, "autoopen: unlink %s failed errno %d", cic_off, errno);
            *err_code = "instmenu.autoopen.remove_failed";
            snprintf(why, sizeof why, T_REMOVE_ON_CIC, "autostart.off");
            *err_why = why;
            return -1;
        }
        if (unlink(cic_run) != 0 && errno != ENOENT) {
            im_cic_log(env, "autoopen: unlink %s failed errno %d", cic_run, errno);
            if (had_off) im_cic_touch_file(cic_off);
            *err_code = "instmenu.autoopen.remove_failed";
            snprintf(why, sizeof why, T_REMOVE_ON_CIC, "autostart.run");
            *err_why = why;
            return -1;
        }
        if (unlink(stick_off) != 0 && errno != ENOENT) {
            im_cic_log(env, "autoopen: unlink %s failed errno %d", stick_off, errno);
            if (had_off) im_cic_touch_file(cic_off);
            if (had_run) im_cic_touch_file(cic_run);
            *err_code = "instmenu.autoopen.remove_failed";
            snprintf(why, sizeof why, T_REMOVE_ON_STICK, "autostart.off");
            *err_why = why;
            return -1;
        }
        /* CarPlay's note that one automatic start did not finish: should it stay, Auto-open is on all the same */
        if (unlink(cic_retry) != 0 && errno != ENOENT)
            im_cic_log(env, "autoopen: unlink %s failed errno %d", cic_retry, errno);
        *new_state = 1;
        im_cic_log(env, "autoopen: ON (removed %s, %s, %s)", cic_off, cic_run, stick_off);
    } else {
        if (im_cic_touch_file(cic_off) != 0) {
            im_cic_log(env, "autoopen: create %s failed errno %d", cic_off, errno);
            *err_code = "instmenu.autoopen.write_failed";
            snprintf(why, sizeof why, T_CREATE_ON_CIC, "autostart.off");
            *err_why = why;
            return -1;
        }
        if (mkdir(env->stick_cplset, 0777) != 0 && errno != EEXIST) {
            im_cic_log(env, "autoopen: mkdir %s failed errno %d", env->stick_cplset, errno);
            unlink(cic_off);
            *err_code = "instmenu.autoopen.write_failed";
            *err_why = T_NO_CPLSET;
            return -1;
        }
        if (im_cic_touch_file(stick_off) != 0) {
            im_cic_log(env, "autoopen: create %s failed errno %d", stick_off, errno);
            unlink(cic_off);
            *err_code = "instmenu.autoopen.write_failed";
            snprintf(why, sizeof why, T_CREATE_ON_STICK, "autostart.off");
            *err_why = why;
            return -1;
        }
        *new_state = 0;
        im_cic_log(env, "autoopen: OFF (%s and %s)", cic_off, stick_off);
    }
    return 0;
}

/* ---- CarPlay's paired phones ---- */

/* What Clear paired phones removes from CarPlay's state folder (<cpl_dir>/state), each with the ".new" it is written
 * through: every phone's pairing and the CIC's own pairing identities, so every phone pairs again as with a new car.
 * Bluetooth link keys (the Phones list), the phones' AirPlay keys, the CIC's AirPlay and screen mirroring identities,
 * the Wi-Fi password, and IM_PAIR_WIRED_DIR. The MFi identity (<cpl_dir>/mfi), the switches and the echo delay
 * (state/echo_ms.txt) stay. */
static const char *const kImPairFiles[] = {"bt_bonds.txt", "airplay-pairings", "airplay-identity", "mirror-identity",
                                           "wifi_psk.txt"};
#define IM_PAIR_FILES (int)(sizeof kImPairFiles / sizeof kImPairFiles[0])
#define IM_PAIR_WIRED_DIR "lockdown" /* wired pairing: the CIC's SystemBUID and a pair record (RSA keys) per phone */

/* Removes path when it is there: 1 removed, 0 not there, -1 (errno) still there. */
static int im_remove_file(const im_cic_env *env, const char *path) {
    if (unlink(path) == 0) {
        im_cic_log(env, "pairing: removed %s", path);
        return 1;
    }
    if (errno == ENOENT) return 0;
    im_cic_log(env, "pairing: unlink %s failed errno %d", path, errno);
    return -1;
}

/* Clears CarPlay's pairings on the CIC (kImPairFiles and IM_PAIR_WIRED_DIR, whole). CarPlay still holds them in
 * memory while it runs, so the CIC is to restart right after. *removed: how many files were removed (0: none was
 * there). Returns 0, or -1 with the error when one is left; the others are removed all the same. */
static int im_pairing_clear(const im_cic_env *env, int *removed_out, const char **err_code, const char **err_why) {
    static char why[96];
    char state[256], path[300];
    DIR *d;
    struct dirent *de;
    int i, k, rc, removed = 0, left = 0;

    *removed_out = 0;
    *err_code = "instmenu.pairing.left";
    *err_why = "";
    if (!env->cpl_dir || snprintf(state, sizeof state, "%s/state", env->cpl_dir) >= (int)sizeof state) {
        *err_why = T_PATH_TOO_LONG;
        return -1;
    }
    for (i = 0; i < IM_PAIR_FILES; i++)
        for (k = 0; k < 2; k++) {
            snprintf(path, sizeof path, "%s/%s%s", state, kImPairFiles[i], k ? ".new" : "");
            if ((rc = im_remove_file(env, path)) > 0) removed++;
            else if (rc < 0 && !left++) {
                snprintf(why, sizeof why, T_REMOVE_ON_CIC, kImPairFiles[i]);
                *err_why = why;
            }
        }
    snprintf(path, sizeof path, "%s/%s", state, IM_PAIR_WIRED_DIR);
    if ((d = opendir(path))) {
        char f[300 + 256];
        while ((de = readdir(d))) {
            if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..")) continue;
            snprintf(f, sizeof f, "%s/%s", path, de->d_name);
            if ((rc = im_remove_file(env, f)) > 0) removed++;
            else if (rc < 0 && !left++) {
                snprintf(why, sizeof why, T_REMOVE_ON_CIC, IM_PAIR_WIRED_DIR "/");
                *err_why = why;
            }
        }
        closedir(d);
        if (rmdir(path) == 0) im_cic_log(env, "pairing: removed %s/", path);
        else if (im_cic_log(env, "pairing: rmdir %s failed errno %d", path, errno), !left++) {
            snprintf(why, sizeof why, T_REMOVE_ON_CIC, IM_PAIR_WIRED_DIR "/");
            *err_why = why;
        }
    } else if (errno != ENOENT) {
        im_cic_log(env, "pairing: opendir %s failed errno %d", path, errno);
        if (!left++) {
            snprintf(why, sizeof why, T_REMOVE_ON_CIC, IM_PAIR_WIRED_DIR "/");
            *err_why = why;
        }
    }
    im_cic_log(env, "pairing: %d files removed, %d left", removed, left);
    *removed_out = removed;
    if (left) return -1;
    *err_code = "";
    return 0;
}

#endif
