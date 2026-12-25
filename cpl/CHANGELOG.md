# CarPlay for the CIC: changes

## 2026.12.25 (r1227)

**Free software, made by the community, for the community. If you paid for this, you have been ripped off.** Get it free at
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

Not proven in a car yet:

- Sharp at its new rate of 20, and Smooth at its new rate of 30.
- The restart after a changed setting, and "Open": tested on a computer, not with an iPhone in a car.
- That the USB hangs are gone. The last test drive had none, but 4.3 minutes are too few to tell.
- The way back to the small picture: only tested on a computer.
