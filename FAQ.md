# FAQ

- [Before you start](#before-you-start)
  - [Which head units work?](#which-head-units-work)
  - [What coding does the car need?](#what-coding-does-the-car-need)
  - [Which USB port do I use?](#which-usb-port-do-i-use)
- [Installing](#installing)
  - [What if my HmiMain build or DSP image is not supported?](#what-if-my-hmimain-build-or-dsp-image-is-not-supported)
  - [Why is Apple CarPlay gone from the menu?](#why-is-apple-carplay-gone-from-the-menu)
  - [Why does the stick do nothing?](#why-does-the-stick-do-nothing)
  - [How do I update to a new release?](#how-do-i-update-to-a-new-release)
- [CarPlay](#carplay)
  - [Where do I get the CarPlay MFi files?](#where-do-i-get-the-carplay-mfi-files)
  - [Which Wi-Fi adapter do I need for wireless?](#which-wi-fi-adapter-do-i-need-for-wireless)
  - [Why does the phone charge but wired CarPlay never start?](#why-does-the-phone-charge-but-wired-carplay-never-start)
  - [What does "USB is down, restart the CIC" mean?](#what-does-usb-is-down-restart-the-cic-mean)
  - [Why is there no microphone in Siri or calls?](#why-is-there-no-microphone-in-siri-or-calls)
  - [Why does the music stop while navigation speaks?](#why-does-the-music-stop-while-navigation-speaks)
- [Other](#other)
  - [Can I use Android Auto and CarPlay on the same CIC?](#can-i-use-android-auto-and-carplay-on-the-same-cic)
  - [What do I collect for a problem report?](#what-do-i-collect-for-a-problem-report)

## Before you start

### Which head units work?

Only **CIC HIGH** (Navigation Professional). CIC MID (Navigation Business, MOTION maps) has no video decoder, so it
cannot run Android Auto or CarPlay; use a third-party box.

How to tell which one you have:

- **Option code:** `609` (Navigation Professional) is CIC HIGH; `606` (Navigation Business) is not. It is in the car's
  order list (FA), which BimmerCode, E-Sys or a VIN decoder shows.
- **Screen:** CIC HIGH has a wide 8.8" or 10.2" screen. Business has a smaller 6.5" one.
- **Installer:** `CICINFO.TXT` on the stick names the project, e.g. `CicHighEceUsaRoot` on CIC HIGH.

Support depends on the **HmiMain build**, not the car model or the head unit's part number. The installer writes the
build to `CICINFO.TXT` on the stick. Compare it with the list in
[`cpl/README.md`](cpl/README.md#supported-hmimain-builds).

### What coding does the car need?

`REMOTE_HMI = aktiv` and `SVS = aktiv`, see [`README.md`](README.md#required-cic-coding). Without `REMOTE_HMI` the
plugin installs but never appears under CD/Multimedia. Cars that came without BMW Apps may also need `A4A`,
`A4A_REMOTE_APPS`, `TERMINAL_UI` and `CONNECTED_DRIVE` set active.

### Which USB port do I use?

The **glovebox** port, for the install stick, the phone cable and the Wi-Fi dongle. On cars with a Combox, the armrest
port goes to the Combox and the CIC never sees the stick.

## Installing

### Can this damage my CIC?

It can leave it without a working menu, or restarting over and over. We have not seen that in a car, but it is possible, and there is no warranty of any
kind. [Before you install](README.md#before-you-install) says how to keep the risk low and what to try if it happens.

### What if my HmiMain build or DSP image is not supported?

The installer stops with `DSP_PATCH_FAILED_UNKNOWN_DSP_IMAGE`, or Connect shows "Unsupported Version".
Dump and extract `HmiMain` and `dvd_dm642.bin` as described in
[`cpl/README.md`](cpl/README.md#supported-hmimain-builds), and keep them: they are what
adding your build takes ([where to report](#what-do-i-collect-for-a-problem-report)). Never upload `fs0.img`: it holds your VIN and other
private data.

### Why is Apple CarPlay gone from the menu?

CarPlay switches itself off when the CIC failed to start several times in a row with it, or was switched off within a minute five times in a row
([the loop guard](cpl/README.md#the-loop-guard)). Plug the install stick in again to bring it back.

### Why does the stick do nothing?

No reboot, no `CICINFO.TXT`? Check the port, then that the stick is FAT32 and the zip's contents are at its root,
not in a folder. Plug it in once the CIC has fully started; a stick that was already in is ignored until you pull it out and
plug it in again.

### How do I update to a new release?

Put the new release on the stick the same way and plug it in again. The CarPlay installer replaces only what changed,
and you can leave `MFI/` out: the identity installed the first time is kept.

## CarPlay

### Where do I get the CarPlay MFi files?

`certificate.p7b` and `identity.pk8` are not in the release, and the maintainers do not hand them out, so please do
not ask for them. Please see the
[Spoolstreet thread](https://spoolstreet.com/threads/apple-carplay-running-on-cic-native.11739/) for more information
on obtaining them.

### Which Wi-Fi adapter do I need for wireless?

One with the Realtek **RTL8821CU** chip, such as the TP-Link Archer T2UB Nano. Other chips, including newer Wi-Fi 6
ones such as the RTL8851BU in the TP-Link Archer TX10UB Nano, do not work: Connect shows "Wi-Fi dongle failed".

### Why does the phone charge but wired CarPlay never start?

Almost always the cable. Use a real data cable, preferably a short USB 2.0 one, and try a few. Keep the phone unlocked
and give the "Trust This Computer" prompt a minute or two.

### What does "USB is down, restart the CIC" mean?

The CIC's USB hung and CarPlay could not get it going again. Unplug the iPhone and plug it in again; if it still does not
connect, restart the CIC. A session that freezes and then shows "Restarting USB..." may recover by itself: give it up to
a minute. With logging on, the `CPLOGS/` folder is what a
[problem report](#what-do-i-collect-for-a-problem-report) needs.

### Why is there no microphone in Siri or calls?

First check the coding `SVS = aktiv`, see [`README.md`](README.md#required-cic-coding). If it is set, `CPLINSTALL.TXT` from the
stick is what a [problem report](#what-do-i-collect-for-a-problem-report) needs.

### Why does the music stop while navigation speaks?

The music is turned down to the car's navigation prompt volume. Turn the volume up while a prompt is playing.

## Other

### Can I use Android Auto and CarPlay on the same CIC?

Yes, one after the other without a reboot. See [`cpl/README.md`](cpl/README.md#android-auto-on-the-same-cic).

### What do I collect for a problem report?

This repository takes no issues at the moment, so there is no place here to send a report yet. Keep these files, so that they are
ready. Please do not send problems with this fork to the projects it is based on: they did not make its changes.

- Car, year, HmiMain build and DSP image (from `CICINFO.TXT`), and the release you installed.
- Phone model and OS version, wired or wireless, and which adapter.
- With **Settings > Advanced > Logging** on and the stick plugged in again after a drive: `CICINFO.TXT`, `CPLINSTALL.TXT` and the `CPLOGS/` folder from the stick.

Never share `fs0.img` or your `MFI/` files.
