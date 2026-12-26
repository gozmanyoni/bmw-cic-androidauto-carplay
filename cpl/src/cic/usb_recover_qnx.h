/* Getting the CIC's USB back when it hangs (usb_recover_qnx.c): logs of the EHCI controller's state,
 * switching the port off and on, and stopping and starting io-usb. Off QNX: stubs that fail. */
#ifndef CIC_USB_RECOVER_QNX_H
#define CIC_USB_RECOVER_QNX_H

#include <stdint.h>

/* One log line with the EHCI controller's PCI status, command, status and port registers, also for an open hang record
 * (usb_hangrec.h). Only reads. */
void cp_ehci_log(const char *when);

/* The EHCI's command, status and CONFIGFLAG, then a line per port with PORTSC's bits. Only reads. */
void cp_ehci_log_ports(const char *when);

/* The same way, the controller's PCI configuration space (00-4F) and its registers 60-7F. Only reads. */
void cp_ehci_log_chip(const char *when);

/* For the log and an open hang record, only on a hang: the controller's list of bulk and control queues (with logs on
 * twice, 20 ms apart), then for 140 ms whether it still moves through them. quick: the list once, a matter of a ms or
 * two. Only reads. */
void cp_ehci_log_queues(int quick);

/* 1 = the controller has stopped running its bulk and control queues, 0 = no sign of that, -1 = not known. Only reads.
 * early, after a few 100 ms of silence: only on the whole picture of the recorded hangs, the same five times within 60 ms:
 * a bulk IN active that has got a part of its bytes, a bulk OUT ready in a queue with nothing before it but not taken
 * up, no queue and not the list pointer moved, while the frames count on and the phone's port is enabled. A phone that
 * is idle, asleep or slow does not look like that: a controller that runs takes up a ready transfer within microseconds.
 * Else: over 60 ms such a ready transfer was not taken up, whatever the rest looks like. */
int cp_ehci_async_stuck(int early);

/* After cp_ehci_async_stuck() said 1: gets the controller going again while io-usb runs and the phone stays connected.
 * Its async schedule off and on from the head of its list; if that does not go off, halted and started, or a light reset,
 * the SOFs gone for well under 3 ms. moved (may be NULL) is asked before it and every 5 ms for up to 200 ms after
 * it: 1 = data has moved since the call, 0 = not yet, -1 = the phone is gone or a transfer ended with an error (then
 * nothing more is done). Logged with the port's register over that time, also into an open hang record.
 * reset: if the list off and on does not help, a light reset (LHCRST) comes next, the first step of the quick recovery
 * (usb_qnx.c). It gets the controller going, not the session: the phone leaves the bus and comes back by itself.
 * 1 = it took up what waited, or data moves, 0 = neither, -1 = not tried (nothing was changed). */
int cp_ehci_fast_unwedge(int reset, int (*moved)(void *user), void *user);

/* Once per process: puts the controller's PCI cache line size and latency timer back to the CIC's (00, 20) if it still has
 * the test values (08, 80) of an earlier version whose process was killed. Else nothing is written. Logged if so. */
void cp_ehci_pci_stock(void);

/* 1: the chip's two slow controllers (OHCI) rest, their state "suspend", while the iPhone is on the fast one (EHCI). At
 * work each writes its frame number into memory every millisecond, also with nothing on its ports, over the same PCI
 * interface as the EHCI's receives. A trial against the EHCI's hangs. One with something on a port is left at work, and
 * something slow that is plugged in meanwhile only works after the session. 0: back to work. A session that was killed
 * before that leaves them at rest until the next one ends or the CIC restarts. Logged. */
void cp_ohci_rest(int rest);

/* Something on an EHCI-owned port: 1, nothing: 0, not known: -1. */
int cp_ehci_connected(void);

/* Any EHCI port handed to a companion OHCI controller (PORT_OWNER): 1, none: 0, not known: -1. */
int cp_ehci_port_owned(void);

/* Takes the power from the EHCI ports with something on them for off_ms: io-usb should report the phone removed and
 * then inserted. With nothing on any, the port that had the phone at the last light reset of cp_ehci_fast_unwedge(), once:
 * it may have left the bus and not come back. 0 = switched off and on, -1 = not possible. */
int cp_ehci_port_cycle(int off_ms);

/* Reads the program and command line of the running io-usb and looks whether it could be started with them again
 * (logged): 0, or -1 if not, or if it does not run. */
int cp_iousb_restartable(void);

/* Ends io-usb (SIGKILL, with the controllers' interrupts and bus mastering off) if it runs, and resets the
 * controllers. 0 = it is gone and they are quiet, -1 = it was left running, the controllers as it had them (also when
 * cp_iousb_restartable() says no), -2 = USB is in an unknown state: killed, but not gone yet or a controller did not
 * reset; or not killed and a controller could not be put back or silenced. Call it again later.
 * Every connection to io-usb in this process is dead after it: disconnect them before cp_iousb_start(). */
int cp_iousb_stop(void);
/* Starts io-usb, as it ran when cp_iousb_stop() or cp_iousb_restartable() last saw it, else as the CIC's starter
 * does, and waits for its name. 0, or -1. */
int cp_iousb_start(void);

#endif
