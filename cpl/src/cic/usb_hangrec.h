/* The record of a USB hang on the CIC's disk, kept whether logging is on or not: CPL_LOGDIR/usbhang.log, which the
 * installer collects with the other logs. Written only on a hang, by a thread of its own; at most two files of
 * CP_HANGREC_FILE_MAX bytes (the older one is usbhang.old).
 *
 * As in the log (cp_log.h), no names, serial numbers, addresses or anything else about the phone's owner. */
#ifndef CIC_USB_HANGREC_H
#define CIC_USB_HANGREC_H

#include "cp_log.h"

#define CP_HANGREC_MAX (12u << 10)        /* bytes of one record; the rest is cut */
#define CP_HANGREC_FILE_MAX (24u << 10)

/* Starts a record in memory; goes on with one that is open. */
void cp_hangrec_open(void);
/* Logs a line (cp_log) and, while a record is open, adds it to that. */
void cp_hangrec(enum cp_log_level level, const char *tag, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));
/* Ends the record and hands it to a thread that writes it: returns at once. Nothing if none is open. */
void cp_hangrec_close(void);

#endif
