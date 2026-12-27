/* How many automatic Connects after a USB hang count against CPL_USB_AGAIN_MAX when a session ends: none any more once
 * the session's picture had been there for CPL_USB_AGAIN_OK_MS, so that only hangs in quick succession (a dead link)
 * use them up. Connect pressed by the user starts the count again, too (cpl_hmi.cpp, do_connect). shown_ms: how long ago the session's first picture came, -1 without one. */
#ifndef CIC_USB_AGAIN_H
#define CIC_USB_AGAIN_H

#include "cpl_paths.h"

static inline int cpl_usb_agains_now(int agains, long shown_ms)
{
    return shown_ms >= (long)CPL_USB_AGAIN_OK_MS ? 0 : agains;
}

/* When to make that Connect: 1 now, 0 not yet, -1 no more. hung: cicplay_usb_hung()'s value, since_ms: since the session's
 * end, plugged_ms: how long something has been on the port without a break (-1: nothing is), closing: the session's
 * display is not closed yet. With 1 the port was switched off and on as the session ended (cp_usb_qnx_closed) and the
 * Connect waits for the phone, about 5 s: no need for the usual cooldown on top, only for CPL_USB_AGAIN_REST_MS and the
 * display. With 2 it was removed, and comes back about a second later: no need for the cooldown once the display is
 * closed, but not before something is on the port, as it may have been unplugged by hand. With 3 the quick recovery is
 * getting the phone back or holds it ready: as soon as the display is closed. */
static inline int cpl_usb_again_go(int hung, long since_ms, long plugged_ms, int closing)
{
    if (since_ms > (long)CPL_USB_AGAIN_GIVE_UP_MS)
        return -1;
    if (closing && since_ms < (long)CPL_AUTO_COOLDOWN_MS)
        return 0;
    if (hung == 3)
        return since_ms >= (long)CPL_USB_AGAIN_QUICK_MS;
    return hung == 2 ? plugged_ms >= (long)CPL_USB_AGAIN_SETTLE_MS : since_ms >= (long)CPL_USB_AGAIN_REST_MS;
}

#endif
