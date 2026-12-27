/* How long a recovery from a USB hang took, from the last data to the first picture, in one log line ("USB recovery:"). Only
 * arithmetic, so that a host test can run it; usb_qnx.c keeps the one there is (cp_usb_qnx_mark). */
#ifndef CIC_USB_RECTIME_H
#define CIC_USB_RECTIME_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum usb_rec_step {
    USB_REC_DATA,                        /* the last bulk IN */
    USB_REC_NOTICED,                     /* the controller was seen stopped, or the phone was reported removed */
    USB_REC_PORT_OFF,                    /* the port's power went off (not in a quick recovery, nor if the phone had left by itself) */
    USB_REC_LISTED,                      /* the phone was found again */
    USB_REC_OPENED,                      /* and the next open has it in CarPlay mode */
    USB_REC_CARKIT,                      /* com.apple.carkit.service is open */
    USB_REC_PICTURE,                     /* the first picture is on the screen */
    /* Only told if they came. */
    USB_REC_RESET,                       /* the controller's light reset: the quick recovery's */
    USB_REC_LET_GO,                      /* the hung session has let go of the phone */
    USB_REC_READY,                       /* the quick recovery has the phone in CarPlay mode, ready for the next session */
    USB_REC_FELL_BACK,                   /* the quick recovery gave up: the port's power comes next */
    USB_REC_NEXT,                        /* the next session asks for the phone */
    USB_REC_STEPS
};

/* ms (CLOCK_MONOTONIC) of each step, 0: not come. */
struct usb_rec {
    int64_t at[USB_REC_STEPS];
    char by[100];                        /* what got it back, for the end of the line */
};

/* The step has come: only its first time counts, and only in a recovery. A picture before the phone was opened again is the
 * hung session's. 1 if it was taken. */
static inline int usb_rec_mark(struct usb_rec *r, enum usb_rec_step step, int64_t now)
{
    if (!r->at[USB_REC_DATA] || r->at[step] || (step == USB_REC_PICTURE && !r->at[USB_REC_OPENED]))
        return 0;
    r->at[step] = now;
    return 1;
}

/* "12.60 s from the last data to the picture: noticed +0.51, port off +0.70, ...; by the port's power": each step's time
 * since the one before it that came, in the order in which they came. One that did not come is "-", if it always should. */
static inline void usb_rec_text(const struct usb_rec *r, char *out, size_t size)
{
    static const char *const kName[USB_REC_STEPS] = {"", "noticed", "port off", "phone listed", "opened", "carkit open",
                                                     "first picture", "controller reset", "session let go", "phone ready",
                                                     "fell back", "next session"};
    int64_t last = r->at[USB_REC_DATA], end = last;
    size_t n;
    int i, k, done[USB_REC_STEPS];
    memset(done, 0, sizeof(done));
    for (i = 1; i < USB_REC_STEPS; i++)
        if (r->at[i] > end)
            end = r->at[i];
    k = snprintf(out, size, "%.2f s from the last data to the %s:", (double)(end - r->at[USB_REC_DATA]) / 1000.0,
                 r->at[USB_REC_PICTURE] ? "picture" : "last step, NO PICTURE");
    n = k > 0 ? (size_t)k : size;
    for (k = 0; k < USB_REC_STEPS - 1 && n < size; k++) {
        const char *comma = k ? "," : "";
        int next = 0;
        for (i = 1; i < USB_REC_STEPS; i++) {
            if (done[i] || (!r->at[i] && i > USB_REC_PICTURE))
                continue;
            if (!r->at[i]) {             /* did not come: after the ones before it in the list */
                int j, before = 0;
                for (j = 1; j < i; j++)
                    before |= !done[j];
                if (!before) {
                    next = i;
                    break;
                }
            } else if (!next || r->at[i] < r->at[next]) {
                next = i;
            }
        }
        if (!next)
            break;
        done[next] = 1;
        if (r->at[next]) {
            n += (size_t)snprintf(out + n, size - n, "%s %s +%.2f", comma, kName[next], (double)(r->at[next] - last) / 1000.0);
            last = r->at[next];
        } else {
            n += (size_t)snprintf(out + n, size - n, "%s %s -", comma, kName[next]);
        }
    }
    if (r->by[0] && n < size)
        snprintf(out + n, size - n, "; by %s", r->by);
}

#endif
