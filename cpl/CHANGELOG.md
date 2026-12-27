# CarPlay for the CIC: changes

A version is the date of the build, plus a number when there is more than one build that day.

## 2026.12.27.5

- **USB: an iPhone unplugged after a hang is noticed.** The port is watched for up to 30 s after a hang; empty for 2 s, the iPhone was
  unplugged and the hang is over. Not tested in a car. Until now:
  - the next Connect could switch off the power of whatever was plugged in instead;
  - after a change to the Wi-Fi dongle, the next Connect still tried the cable;
  - Auto-open missed an iPhone that was plugged in again within about 7 s.

## 2026.12.27.4

- **USB: a quick recovery after a hang**, meant to bring the picture back in about 9 to 10 s instead of 13 to 17. In the one hang in a car so
  far it took 9.9 s. The hangs themselves are as before.
  - The stopped controller is reset at once. Until now BMW's driver did that itself, but only after waiting 3 s for the iPhone's first
    answer. The iPhone should then come back without its port's power being switched, about 1 s later.
  - The change to the iPhone's CarPlay mode is made while the old session is still closing, and the next Connect starts as soon as the old
    picture is closed, not 3 s after the session's end.
  - If the iPhone does not come back that way, its port is switched off and on as before, up to about 2 s later than before.
  - `quickrec.off` in `CPLSET` turns it off.
- Every wired connect: the waits between looks at io-usb's list end as soon as the list changes.
- `cicplay.log`: `USB recovery:` has more steps, in the order in which they came, and says which way the iPhone came back and why.

## 2026.12.26.15

- **Video helper:** the DSP connection is really freed at the end of a session (`dspipc_destroy` got the handle's address instead of the
  handle). `cicaalive.log` says so if it fails: `dspipc_destroy rc=`. Not tested in a car.

## 2026.12.26.14

- **USB: CarPlay is back sooner after a hang**: 13.4 s after the last data in the one hang so far, instead of about 24. The hangs themselves are
  as before.
  - The iPhone's port is switched off and on as soon as the hung session has let go of the iPhone, not only in the next Connect. Its
    5 s until it is back now run while the session ends.
  - CarPlay connects again 3 s after the session's end instead of 5.
  - The iPhone is looked at at once when it comes back after the request for CarPlay (1.8 s, on every connect).
  - The iPhone (iOS 27.0.1) now says in another way that its network link is up. It was not understood, so every connect waited 3 s
    for nothing.
- `cicplay.log`: one line per recovery, `USB recovery:`, with the whole time and its parts.
- With the loop guard of 2026.12.26.12. (An unpublished USB trial build had that number too; that trial is not in here.)

Ran in one car for about 70 seconds of pictures: 1 USB hang, from which it recovered by itself, and no crash of the CIC's interface.

## 2026.12.26.12

- **Loop guard:** CarPlay switches itself off when the CIC keeps failing to start with it: after 2 starts in a row in which HmiMain crashed, or 5 in a row
  that were cut short without a crash dump. A start counts as good after 60 seconds, or once Connect is pressed. CarPlay is then gone from the menu;
  plug the install stick in again to bring it back. See [The loop guard](README.md#the-loop-guard).
- **Recovery stick:** the instructions were wrong. A stick that is already in when the CIC starts is ignored: plug it in about 40 seconds after the start.
- Everything else is as in 2026.12.26.11.

Tested on a computer and in an emulated CIC only, not in a car.

## 2026.12.26.11

- **One DSP decoder for every CIC**, instead of one for each of five DSP images. The installer fills in the addresses of the car's DSP image:
  from a table for the known ones, or found in the image. If one is in doubt, that image is refused.
- **New HmiMain:** B1203-490-1203A Build 100 (DSP image 2363004) is listed, with everything the other builds of its family have.
  Its addresses were read from the file; no car with it has tried this build.
- **CIC versions that are not listed (experimental, off by default):** with `CPLSET/findhmi.on` on the stick, the installer looks for the
  addresses CarPlay needs in the running HmiMain and installs only if every one is certain, in HmiMain and in the DSP image. They are used only
  after Connect is pressed; if HmiMain ends then, they are not used again. See [HMI_AUTODETECT.md](docs/HMI_AUTODETECT.md).
- **Installer:** the DSP decoder is installed again. `dspload` asked for its work file in `/tmp` to be written to disk; `/tmp` is memory
  on a CIC and refuses that, so the first build with one decoder for every CIC installed CarPlay without a decoder.
- **Russian:** CICs with Russian menus are recognised, and the phone, pairing and dark mode pages are translated (by n1k0lay).
- USB, picture and sound are as in 2026.12.26.10.

In a car on 26 December 2026, in Balanced, with the DSP image 2363004: it installed and ran two sessions, 1.6 minutes of pictures in all, with no
decode errors and no crash. The first ended with a USB hang; CarPlay's picture was back about 23 s later. Detection in an unlisted CIC, and the other
DSP images, have not been tried in a car.

## 2026.12.26.10

- **USB:** the wake-up of 2026.12.26.8 is out again: it did not help in the car. After a hang it is as in 2026.12.26.7: the controller's
  list of transfers is switched off and on once, and if no data moves CarPlay connects again.

Tested on a computer only, not in a car.

## 2026.12.26.9

- Built with GCC only: `tools/build.sh`. The head unit code with the public GCC 13 toolchain instead of QNX's gcc 3.3.5, the DSP decoder
  with GCC instead of TI's compiler. The scripts for the old compilers are gone. `cicplay.log` names the compiler.
- A test: the picture modes offer 25 (Sharp), 40 (Balanced) and 50 (Smooth) pictures a second instead of 20, 30 and 30.
- Otherwise the same as 2026.12.26.8.

In a car on 26 December 2026, in Balanced, with the DSP image 2363004: it installed and ran two sessions, of 5 minutes each. The first
ended with a USB hang. The wake-up did not heal it: the iPhone went to sleep as it should, but left the bus right after the wake-up
signal. It was on the bus again about 51 s after the hang, and CarPlay ran again after 61 s.

## 2026.12.26.8

- **USB, a trial:** when the USB controller hangs, the session is not given up at once. The controller is reset without its ports and the
  iPhone, which goes to sleep when it hears nothing for 3 ms, is woken. If data moves again the session goes on; if not, CarPlay
  connects again as before. A hang is also noticed sooner, about 0.2 s after a send gets stuck.
- The attempts that never helped, the controller's lists off and on, are gone.

Tested on a computer only, not in a car.

## 2026.12.26.7

- **USB, a trial against the hangs:** the USB chip's two slow controllers, which the CIC lets run all the time, rest while an
  iPhone is connected.
- **USB:** reads of up to 16384 bytes again. Smaller ones (2048, and 1024 in 2026.12.26.6) did not keep it from hanging.
- `cicplay.log` tells more of a hang: how far the controller wrote past a buffer (up to 4096 bytes) and whether that repeats.
- Without the slow USB of 2026.12.26.2 to .5, which was too slow, and the 1024-byte reads of .6. 2026.12.26.4 is a build of another branch.

Tested on a computer only, not in a car.

## 2026.12.26

- **Picture:** when the CIC's graphics turn out not to be able to stretch Balanced or Smooth, the video memory reserved for it
  (6 to 8 MB) is given back at once, and the same test is not made again at every Connect.
- With the changes of 2026.12.25.5. The logs of 2026.12.25.2, from 25 December, show this number, too: that build is another one.

Tested on a computer only, not in a car.

## 2026.12.25.5

- **Calls:** with a silent microphone, the other side of a call no longer hears itself; the microphone itself stays silent.
  Only the microphone's own channel is sent now, never the one that carries what the car plays (from wdijahah's
  2026.12.19).

Tested on a computer only, not in a car.

## 2026.12.25.4

- **USB:** connecting ends at its time limit and at Disconnect also when the iPhone comes back in its old configuration again
  and again; it could go on switching it without end. An iPhone that the CIC still lists but that no longer answers is not
  switched any more, and the log says to replug it or try another cable.
- **Picture:** when Balanced or Smooth cannot be stretched, the small picture is centred in height, too. It was at the top,
  with what was left in video memory below it.

Tested on a computer only, not in a car.

## 2026.12.25.3 (r1229)

Built as r1229 with the number 2026.12.27, which it shows in the car; the next build carries the corrected number.

Only the text on the About page differs from 2026.12.25.2.

- Settings > **About** says it in a friendlier way: "Free software, made by the community, for the community. You should never
  have to pay for it. If someone sold it to you, ask for your money back."

Not tried in a car yet.

## 2026.12.25.2 (r1228)

First published as 2026.12.26; its logs show that name.

Only the Settings menu differs from 2026.12.25.

- **Settings** is short now: Picture, Auto-open, Dark mode, Advanced, About.
- **Advanced** is new, with the rest: Driver's side, Send car position to iPhone, Disconnect delay, Show car warnings over
  CarPlay, Logging, Reconnect now.
- "CIC messages over CarPlay" is called **Show car warnings over CarPlay**. It is still off by default and still takes effect
  after a restart of the CIC.
- **Charging by cable** is out of the menu. A value chosen before stays and works; for troubleshooting it is `charge_ma` in
  `settings.txt`, and `cicplay.log` says when it is not the default of 500.

In a car on 25 December 2026, by cable: 2 sessions with 1.0 and 1.4 minutes of streaming, both Balanced, no USB hang. CarPlay
restarted by itself after Dark mode was changed and was back in 11 seconds.

## 2026.12.25 (r1227)

**Free software, made by the community, for the community.** Get it free at
https://github.com/gozmanyoni/bmw-cic-androidauto-carplay.

- Settings > **Picture**: Sharp (full size, fewer pictures), Balanced (the default) and Smooth (softer, lightest to decode,
  steadiest motion) take the place of the frame rate. A frame rate chosen before is turned into the nearest mode.
- Balanced and Smooth fill the screen by the CIC's own hardware, from the first picture on. If that does not work, the
  picture is shown small and centred instead.
- Settings has its own pages, with everything in one file, `settings.txt`.
- Settings that need a new session (picture, driver's side, charging, car position, Dark mode from "Never") restart CarPlay by
  themselves, once, a few seconds after the last change, and not during a call or Siri.
- While an iPhone is connected the CarPlay page's first button says **Open** instead of Connect.
- Settings > **About**: the version, where to get this for free, and everyone who worked on it.
- The switch files of the test builds are gone, from the code and, by the next install, from the car: `l1scale.on`, `res.txt`,
  `field50.on`, `tvofree.on`, `usbfast.off`, `usbsmall.off`, `usbfs.on`.

In a car on 25 December 2026, by cable: 3 sessions with 0.4, 0.5 and 0.8 minutes of streaming (Balanced, Sharp, Balanced), no
crash, no USB hang.

- Connect, the picture mode and the driver's side worked. CarPlay restarted by itself after both changes and was back in about 11
  seconds; it could then be opened again in the same session.
- With the car switched off CarPlay paused, and disconnected after the 5 seconds set.

Not proven in a car yet:

- Sharp at 20: only about 7 seconds on the screen, about 18.5 pictures a second. Smooth at 30: not used.
- That the first button reads "Open": the logs do not record it.
- That the USB hangs are gone. With r1226a, this build and 2026.12.25.2 there are 8.4 minutes without one; at the earlier rate that
  happens by luck in about 1 of 29 cases.
- The way back to the small picture: only tested on a computer.
