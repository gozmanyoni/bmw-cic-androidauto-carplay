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
 * 1 = it took up what waited, or data moves, 0 = neither, -1 = not tried (nothing was changed). */
int cp_ehci_fast_unwedge(int (*moved)(void *user), void *user);

/* Once per process: puts the controller's PCI cache line size and latency timer back to the CIC's (00, 20) if it still has
 * the test values (08, 80) of an earlier version whose process was killed. Else nothing is written. Logged if so. */
void cp_ehci_pci_stock(void);

/* Something on an EHCI-owned port: 1, nothing: 0, not known: -1. */
int cp_ehci_connected(void);

/* Any EHCI port handed to a companion OHCI controller (PORT_OWNER): 1, none: 0, not known: -1. */
int cp_ehci_port_owned(void);

/* Takes the power from the EHCI ports with something on them for off_ms: io-usb should report the phone removed and
 * then inserted. 0 = switched off and on, -1 = not possible. */
int cp_ehci_port_cycle(int off_ms);
/* The same for one port alone. */
int cp_ehci_port_cycle_one(int port, int off_ms);

/* Gives the iPhone's port to its companion OHCI controller: the phone comes back there at full speed (12 Mbit/s). Only
 * if exactly one port is in use, with a high-speed device running on it, and io-usb runs the companion. Every step is logged.
 * No transfer may be out to the phone. 1 = the companion has *port, 0 = it does not stay there: the phone comes back on
 * the EHCI, -1 = not tried, the phone stays as it is. */
int cp_ehci_to_companion(int *port);
/* Who has the port: 1 = the companion, with something on it, 2 = the companion, with nothing on it (yet), 0 = the EHCI,
 * -1 = not known. */
int cp_ehci_companion_has(int port);
/* 1 = something is connected to the EHCI's port that io-usb has not taken up (not enabled), 0 = not so, -1 = not known.
 * What io-usb has enabled is not waiting: it may be another device by now. */
int cp_ehci_port_lost(int port);
/* Takes the port back (the phone then comes back at high speed): 0, also if the EHCI had it already, or -1. */
int cp_ehci_port_back(int port);
/* The port an earlier process gave to the companion and did not take back (it was killed; the note is in RAM), else -1. */
int cp_ehci_companion_left(void);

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
