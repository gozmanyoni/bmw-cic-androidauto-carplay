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

/* 1 = the controller has stopped running its bulk and control queues: over 60 ms it did not take up a transfer that is
 * ready in a queue with nothing before it (while it runs that is a matter of microseconds, also with a phone that
 * accepts nothing). 0 = no sign of that, -1 = not known. Only reads. */
int cp_ehci_async_stuck(void);

/* After cp_ehci_async_stuck() said 1: gets the controller going again while io-usb runs and the phone stays connected, by
 * its async schedule off and on, or a light reset with the SOFs gone for well under 3 ms. Logged, also into an open hang
 * record. 1 = it took up what waited, 0 = it did not, -1 = not tried (nothing was changed). */
int cp_ehci_fast_unwedge(void);

/* Turns off the ISP156x's buffering ahead of the PCI bus ("ring buffering" of IN data, "watermark" of OUT data) by its
 * register 0x6C, for the session: only the ISP1564's data sheet describes it, the ISP1562's calls it reserved. So only on
 * a 1131:1562 with the ISP1562's register layout, only if it reads 0 (or already 3: left by a session whose process was
 * killed, and taken over; with CPL_USBRING_OFF put back to 0), and if it then does not read back what was written it
 * is set to 0 again. Logged. Until cp_ehci_untune(), cp_ehci_fast_unwedge() writes it again if a reset cleared it; the
 * recoveries that reset the whole controller are only run before a session's start, so before this. */
void cp_ehci_tune(void);
/* At the session's end: back to 0, if cp_ehci_tune() changed it. */
void cp_ehci_untune(void);
/* What cp_ehci_tune() last came to, a few words for the log. */
const char *cp_ehci_tune_state(void);

/* Something on an EHCI-owned port: 1, nothing: 0, not known: -1. */
int cp_ehci_connected(void);

/* Any EHCI port handed to a companion OHCI controller (PORT_OWNER): 1, none: 0, not known: -1. */
int cp_ehci_port_owned(void);

/* Takes the power from the EHCI ports with something on them for off_ms: io-usb should report the phone removed and
 * then inserted. 0 = switched off and on, -1 = not possible. */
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
