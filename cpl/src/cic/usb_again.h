/* How many automatic Connects after a USB hang count against CPL_USB_AGAIN_MAX when a session ends: none any more once
 * the session's picture had been there for CPL_USB_AGAIN_OK_MS, so that only hangs in quick succession (a dead link)
 * use them up. shown_ms: how long ago the session's first picture came, -1 without one. */
#ifndef CIC_USB_AGAIN_H
#define CIC_USB_AGAIN_H

#include "cpl_paths.h"

static inline int cpl_usb_agains_now(int agains, long shown_ms)
{
    return shown_ms >= (long)CPL_USB_AGAIN_OK_MS ? 0 : agains;
}

#endif
