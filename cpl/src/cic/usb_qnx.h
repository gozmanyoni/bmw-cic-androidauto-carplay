/* struct cp_usb and struct cp_usb_ncm on the CIC (QNX 6.3.2 io-usb, libusbdi).
 * Compiles to stubs off QNX, so libcicplay builds on a host. */
#ifndef CIC_USB_QNX_H
#define CIC_USB_QNX_H

#include <stdint.h>

#include "usb_rectime.h"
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
/* The session has let go of its phone. If USB hung, the port goes off and on now, on a thread, not only in the next
 * cp_usb_qnx_open(), which waits for what is left of it. Until the phone is back (7 s at most) it counts as present and the
 * link as dead, and its return is not told to the watch: nobody plugged it in.
 * If the hung session had got the controller going (the quick recovery, off with CPL_QUICKREC_OFF), the thread first waits
 * for the phone to come back without that, asks it for its CarPlay mode and holds it for the next cp_usb_qnx_open(). Only if
 * it does not come back the port goes off and on. */
void cp_usb_qnx_closed(void);
/* A step of the recovery after a hang, if there is one going on: with the first picture its log line comes. */
void cp_usb_qnx_mark(enum usb_rec_step step);
/* How USB hung in the last session, 0 if not: 1 = cp_usb_qnx_dead(), 2 = and the phone was reported removed then, at the
 * hang or within 10 s of the attempt to get the controller going. 3 = the quick recovery is at work or holds the phone
 * ready; it becomes 1 if that gives up. Until the next cp_usb_qnx_open(), until the phone is unplugged (the port
 * empty for 2 s with its power on); 2 for some 30 s at most. */
int cp_usb_qnx_hung(void);
/* A session without the cable starts: how the last one ended says nothing about its end. */
void cp_usb_qnx_hung_over(void);
/* Is anything on a USB port, by the controllers' registers, whether io-usb lists it or not? Also 1 if not known. */
int cp_usb_qnx_plugged(void);
/* Not 0 if that did not help in the last cp_usb_qnx_open(). 1: io-usb is down, or cannot be reached, probably until the
 * CIC restarts. 2: io-usb still runs, but the iPhone hangs or did not come back: replugging it may help. */
int cp_usb_qnx_lost(void);
/* Called around such a restart, on the opening thread: 0 = io-usb is gone (close other connections to it now),
 * 1 = the new one is up. */
void cp_usb_qnx_on_restart(void (*hook)(int up));

/* Since the last cp_usb_qnx_open() had its phone. */
struct cp_usb_qnx_counts {
    uint32_t in_bytes, out_bytes;    /* modulo 2^32, over all sessions: for differences */
    unsigned in, out;            /* completed bulk transfers, NCM and usbmux together */
    unsigned hangs, moved;       /* USB hangs, and after how many of them data moved again within the session */
    unsigned mux_read;           /* the size of the usbmux reads */
};
void cp_usb_qnx_counts(struct cp_usb_qnx_counts *c);

#endif
