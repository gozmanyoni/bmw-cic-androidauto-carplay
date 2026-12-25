# CarPlay for the CIC: changes

## Next

- **USB:** connecting ends at its time limit and at Disconnect also when the iPhone comes back in its old configuration again
  and again; it could go on switching it without end. An iPhone that the CIC still lists but that no longer answers is not
  switched any more, and the log says to replug it or try another cable.
- **Picture:** when Balanced or Smooth cannot be stretched, the small picture is centred in height, too. It was at the top,
  with what was left in video memory below it.

Tested on a computer only, not in a car.

## 2026.12.27 (r1229)

Only the text on the About page differs from 2026.12.26.

- Settings > **About** says it in a friendlier way: "Free software, made by the community, for the community. You should never
  have to pay for it. If someone sold it to you, ask for your money back."

Not tried in a car yet.

## 2026.12.26 (r1228)

Only the Settings menu differs from 2026.12.25.

- **Settings** is short now: Picture, Auto-open, Dark mode, Advanced, About.
- **Advanced** is new, with the rest: Driver's side, Send car position to iPhone, Disconnect delay, Show car warnings over
  CarPlay, Logging, Reconnect now.
- "CIC messages over CarPlay" is called **Show car warnings over CarPlay**. It is still off by default and still takes effect
  after a restart of the CIC.
- **Charging by cable** is out of the menu. A value chosen before stays and works; for troubleshooting it is `charge_ma` in
  `settings.txt`, and `cicplay.log` says when it is not the default of 500.

Not tried in a car yet.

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

In a car on 25 December 2026, by the user's report: Connect, switching between the picture modes and the driver's side worked,
without a crash. There are no logs of it.

Not proven in a car yet:

- How many pictures a second Sharp at 20 and Smooth at 30 really show: used, not measured.
- "Open": tested on a computer, not with an iPhone in a car.
- That the USB hangs are gone. The last drive with logs (r1226a) had none, but 4.3 minutes are too few to tell.
- The way back to the small picture: only tested on a computer.
