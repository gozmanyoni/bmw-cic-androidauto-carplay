/* struct cp_usb and struct cp_usb_ncm on the CIC (QNX 6.3.2 io-usb, libusbdi).
 * Compiles to stubs off QNX, so libcicplay builds on a host. */
#ifndef CIC_USB_QNX_H
#define CIC_USB_QNX_H

#include <stdint.h>

#include "wired/cp_usb.h"

/* Waits until deadline_ms (CLOCK_MONOTONIC milliseconds) for an iPhone,
 * switches it to its CarPlay configuration (vendor request 0x52, index 4,
 * then waits for it to come back), attaches the usbmux interface and, when
 * ncm is not NULL, the CDC NCM communication + data interfaces (data
 * alternate setting 1). cancelled may be NULL. Returns NULL (logged) on
 * failure; *ncm is then NULL too. */
struct cp_usb *cp_usb_qnx_open(int64_t deadline_ms, int (*cancelled)(void), struct cp_usb_ncm **ncm);

/* Watches for an iPhone (05ac:12a8 / 12ac) being attached (any configuration). arrived is
 * called on a libusbdi thread, at most once per attach, and must return at
 * once. Returns 0, or -1 if io-usb cannot be reached. */
int cp_usb_qnx_watch_start(void (*arrived)(void *user), void *user);
void cp_usb_qnx_watch_stop(void);
/* 1 if an iPhone (the same ids) is attached now. */
int cp_usb_qnx_apple_present(void);

/* 1 if the last session ended because USB hung (no transfer completes, no removal reported) and the phone has not
 * been seen to leave since. cp_usb_qnx_open() then gets USB going first: the phone's port off and on, a second time
 * for longer, then a restart of io-usb if that is sure to work, each once per open; it does so too when it finds the
 * link dead itself (see usb_recover_qnx.h). */
int cp_usb_qnx_dead(void);
/* How USB hung in the last session, 0 if not: 1 = cp_usb_qnx_dead(), 2 = and the phone was reported removed then, at the
 * hang or within 10 s of the attempt to get the controller going. Until the next cp_usb_qnx_open(). */
int cp_usb_qnx_hung(void);
/* Is anything on a USB port, by the controllers' registers, whether io-usb lists it or not? Also 1 if not known. */
int cp_usb_qnx_plugged(void);
/* Not 0 if that did not help in the last cp_usb_qnx_open(). 1: io-usb is down, or cannot be reached, probably until the
 * CIC restarts. 2: io-usb still runs, but the iPhone hangs or did not come back: replugging it may help. */
int cp_usb_qnx_lost(void);
/* Called around such a restart, on the opening thread: 0 = io-usb is gone (close other connections to it now),
 * 1 = the new one is up. */
void cp_usb_qnx_on_restart(void (*hook)(int up));

/* Full speed (cpl_paths.h CPL_USBFS_ON): the opened phone's USB runs at 12 Mbit/s, not at high speed. */
int cp_usb_qnx_slow(void);
/* CarPlay is there on the opened phone. A session that we put at full speed and that ends without this call, not unplugged
 * nor cancelled (the open's cancelled()), ends full speed until HmiMain restarts if transfers failed or after
 * cp_usb_qnx_no_carplay(); for no reason seen here only the second time in a row. */
void cp_usb_qnx_came_up(void);
/* CarPlay did not come up in time. At full speed cp_usb_qnx_hung() is then 2 after the session: Connect again. */
void cp_usb_qnx_no_carplay(void);
/* CarPlay will not come up, for a reason that has nothing to do with USB's speed (why, a literal): such a session does not
 * count, unless transfers failed, too. Before it is closed. */
void cp_usb_qnx_not_the_link(const char *why);
/* 1, once, after such a failed session (not after cp_usb_qnx_not_the_link's); the next open is then at high speed. */
int cp_usb_qnx_slow_failed(void);

/* Since the last cp_usb_qnx_open() had its phone. */
struct cp_usb_qnx_counts {
    uint32_t in_bytes, out_bytes;    /* modulo 2^32, over all sessions: for differences */
    unsigned in, out;            /* completed bulk transfers, NCM and usbmux together */
    unsigned hangs, moved;       /* USB hangs, and after how many of them data moved again within the session */
    unsigned mux_read;           /* the size of the usbmux reads */
};
void cp_usb_qnx_counts(struct cp_usb_qnx_counts *c);

#endif
