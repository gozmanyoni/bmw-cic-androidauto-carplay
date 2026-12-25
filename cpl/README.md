# cpl: CarPlay for the BMW CIC

CPPlugin and libcicplay: wired and wireless Apple CarPlay on the CIC HIGH head unit (QNX 6.3.2, SH4), with its
installer and the stick's settings. It is installed by its own USB stick and leaves Android Auto (`../aa/`) alone.

## Getting the sources

```
git clone --recurse-submodules <this repo>      # or, after a plain clone: git submodule update --init --recursive
```

The build uses mbed TLS from `aa/third_party/mbedtls`, FAAD2, lwIP and Monocypher from `cpl/third_party/` (all git
submodules), the c64avc decoder from `com/c64avc/` and the RTL8821CU firmware from `com/wireless/realtek/`.

## What you need

- **QNX Momentics 6.3.0 SP3**, its SH4 GNU tools (`ntosh-gcc-3.3.5` ...): `QNX_HOST` / `QNX_TARGET` point at it.
  No Windows machine? See [Building on macOS or Linux](#building-on-macos-or-linux-docker).
- **TI C6000 code generation tools 7.4.24** (the last release for the plain C64x): `TI_CGT` points at it.
- Python 3.9+, and Pillow for `cpl/tools/make_oem_icon.py`.
- An **MFi identity** (`certificate.p7b`, `identity.pk8`: an Apple MFi accessory certificate and its private key,
  PKCS#8 DER) in a directory of your own, outside the repo: `MFI_DIR`. Without it the stick is built without `MFI/`
  and CarPlay will not connect. **It is not provided by this project**; only use credentials you are entitled to,
  and never commit or publish them.
- The **CIC coding** in the [top-level README](../README.md#required-cic-coding) (`REMOTE_HMI`, `SVS`).
- Optional, for wireless: an RTL8821CU Wi-Fi + Bluetooth USB dongle (see [Wireless](#wireless)).

## Building the stick

From the repository's root:

```bash
python3 cpl/tools/make_oem_icon.py --out /path/to/icons      # once: the CarPlay OEM exit icons
QNX_HOST=... QNX_TARGET=... TI_CGT=... DSP_BUILD=/path/to/dsp-build \
MFI_DIR=/path/to/mfi ICONS_DIR=/path/to/icons \
    python3 cpl/tools/build.py --out /path/to/out
```

`make_oem_icon.py` downloads an SF Symbols glyph by default; Apple licenses those for Apple-platform apps only, so
for anything you share pass your own picture with `--input my_icon.png`. `DSP_BUILD` is where the c64avc blobs were
built (`com/c64avc/scripts/dsp_build.sh`, see [com/c64avc/README.md](../com/c64avc/README.md); default `build/dsp`).

The stick is `out/usb/` (copy its contents to the root of a FAT32 stick); `out/cic_cpl-<version>.zip` is the same
without the MFi identity, and `out/cic_cpl-recovery.zip` is a stick that uninstalls CarPlay. `--no-blob` builds
without the DSP decoder blobs (the TI tools are then not needed).

### Building on macOS or Linux (Docker)

The **Linux-host** ISO of QNX Momentics 6.3.0 SP3 has the same SH4 tools as 32-bit x86 Linux programs. Its 2006
installer does not run on a current system, and is not needed: `tools/qnx630/extract_qnx630.py` unpacks the
toolchain straight from the ISO's installer payload (the SH4 host tools and target files, the 6.3.2 Core OS update
on the same ISO laid over them, and the `ntosh-*` names and `libX.so` links the installer would make).
`tools/qnx630/build.sh` then runs `build.py` in a `linux/386` Docker container (QEMU on Apple Silicon, about 5 minutes
for a full build).

```bash
python3 tools/qnx630/extract_qnx630.py /path/to/qnx-momentics-...-6.3.0-sp3-linux-host.iso   # once: -> ~/qnx630
MFI_DIR=/path/to/mfi ICONS_DIR=/path/to/icons tools/qnx630/build.sh cpl     # or: build.sh cpl --no-blob
tools/qnx630/build.sh aa                                                    # AAPlugin
```

`build.sh` mounts the repository at `/cic-repo` and passes `ICONS_DIR`, `MFI_DIR`, `MBEDTLS_DIR`, `TI_CGT` and
`DSP_BUILD` through, mounting the ones outside the repository read-only. Output goes to `build.py`'s default
(`cpl/out`, `aa/out`). `QNX630_DIR` picks another toolchain directory; `build.sh shell` opens a shell with the tools
on `PATH`.

The TI C6000 7.4.24 tools for the DSP blobs run in the same container. Download
`ti_cgt_c6000_7.4.24_linux_installer_x86.bin` from <https://www.ti.com/tool/download/C6000-CGT/7.4.24> (TI account
and export approval), then install it, which accepts TI's license:

```bash
docker run --rm --platform linux/386 -v ~/Downloads/ti_cgt_c6000_7.4.24_linux_installer_x86.bin:/i.bin:ro \
    -v ~/ti:/opt/ti qnx630-sh4 sh -c 'cp /i.bin /tmp/i && chmod +x /tmp/i && /tmp/i --mode unattended --prefix /opt/ti'
```

The installer adds `c6000_7.4.24` to the prefix, so this gives `~/ti/c6000_7.4.24`, which `build.sh` uses as `TI_CGT`
when `TI_CGT` is not set. With it `build.sh cpl` builds the blobs too; without it, use `build.sh cpl --no-blob`.

## Installing

1. Copy **the contents** of `out/usb/` to the root of an empty FAT32 USB stick (`copie_scr.sh`, `VERSION`, `CPL/`,
   `CPLSET/`, `ICONS/` and, from `MFI_DIR`, `MFI/`).
2. With the car on and the CIC fully started, plug the stick in. The CIC runs `copie_scr.sh`: it installs only what
   changed and **reboots the CIC once** if anything did. It never modifies the stock DSP image or HmiMain (a patched
   copy of the DSP image is kept on the HDD).
3. Read `CPLINSTALL.TXT` on the stick: `INSTALLED ...` lines, and no `WARNING no MFI/` or `CPL_INSTALL_STOPPED`.
4. Remove the stick: the car's USB port is needed for the iPhone (wired) or the dongle (wireless).

Installed: `Plugins/CPL/CPPlugin.{so,xml,manifest}` on the flash, everything else in `/mnt/hbdebug/cpl/` (pairing
state in `/mnt/hbdebug/cpl/state`, kept across installs). Android Auto (`../aa/`) is installed by its own stick and
both can be installed side by side.

## Using it

**Multimedia → Apple CarPlay** shows **Connect**, **Disconnect**, **Phones** and **Settings**, and a status line.

1. Press **Connect**, then plug in the iPhone (wired), or with the dongle plugged in, pair the iPhone with the car
   name (default "BMW") over Bluetooth (wireless).
2. Accept the iPhone's prompts (Trust / Use CarPlay). The first pairing takes longer; it is then kept.
3. The iDrive controller, the steering-wheel keys and the voice button (Siri) go to CarPlay; **MENU** returns to the
   car's UI and the Apple CarPlay entry brings CarPlay back. Music, calls and Siri use the car's audio.
   (TODO: steps 1 and 3 are read from the code, not yet confirmed in a car; corrections welcome.)
4. **Auto-open** starts CarPlay by itself when an iPhone is connected (off by default).
5. Driver's side, GPS, frame rate and the rest: [Settings](#settings-on-the-cic-settings-button). Another phone:
   [Phones](#phones).

## Stick settings (`CPLSET/`)

Nothing here is needed for normal use: what the driver chooses is on the CIC's [Settings](#settings-on-the-cic-settings-button)
pages and kept in the car. `settings.txt`, `autostart.off` and `logs.on` on the stick are only taken by the first install;
after that the car's own stay, whatever the stick has. The other files are for experiments and special cases.

| File | Meaning |
|---|---|
| `settings.txt` | first install only: Settings to begin with, `key=value` lines (see [Settings](#settings-on-the-cic-settings-button)) |
| `autostart.off` | first install only: Auto-open off |
| `logs.on` | first install only: logging on |
| `buttons.txt` | see [Button remapping](#button-remapping-cplsetbuttonstxt) |
| `phone.png`, `phone.default` | your own icon on the Phones page, and back to the default: see [Your own icon](#your-own-icon-cplsetphonepng) |
| `nosvs.on` | see [Troubleshooting](#troubleshooting) |
| `field50.on` | measurement mode only, see [Display cadence measurement](#display-cadence-measurement-cplsetfield50on) |
| `tvofree.on` | experiment only, see [Decoding without tvo's pace](#decoding-without-tvos-pace-cplsettvofreeon) |
| `res.txt` | experiment only: picture size asked from the iPhone, see [Full screen from a smaller picture](#full-screen-from-a-smaller-picture-cplsetl1scaleon-restxt) |
| `usbfast.off` | present: a stopped USB controller is not got going within the session (see [Logs](#logs)); the session ends and USB is recovered by the next Connect |
| `usbsmall.off` | present: USB transfers from the iPhone of up to 16384 bytes, as before, instead of 2048 (see [Logs](#logs)) |
| `usbfs.on` | experiment only: the cable's USB at 12 Mbit/s, see [USB at full speed](#usb-at-full-speed-cplsetusbfson) |
| `l1scale.on` | experiment only, with `4` in it: stretches a smaller picture to the full screen, same section |

An experiment's file removed from the stick is removed from the car at the next install; `buttons.txt` and `phone.png` are only ever set.
A `switches.list` on the stick names further switch files it manages.

## Logs

With logging on (the **Logging** button or `CPLSET/logs.on`), CarPlay writes to `/mnt/hbdebug/cpl/logs/`. The next
time a CarPlay stick is installed, the logs (with `sloginfo` and any crash dumps) are moved to `CPLOGS/<n>/` on the
stick. Attach them, with `CPLINSTALL.TXT`, to bug reports.

If a wired iPhone does not show up, look at the `usb-recover` lines `EHCI wait:`, `EHCI timeout:` and `EHCI cancel:` in
`cicplay.log`, and judge port 0: `OCA1` / `OVER-CURRENT` or `PP0` there means that the port tripped or lost power. Port 1
normally reads `00000000`.

The CIC's USB controller can stop during a wired session. In cars that happened 6 times in about 13 minutes of streaming,
5 times in 12.8 minutes with the first build that stretched the picture, and twice in 4 minutes with the one after it.
What causes it is not known. These did not cure it: transfers of at most 2048 bytes (`usbsmall.off` goes back to 16384);
register `6C`, which does nothing here; and two PCI settings (cache line size 32 bytes, latency timer 128): one hang in 0.8
minutes with them, one in 3.2 minutes with the CIC's own, too few to compare, but not a cure, so they are left as the CIC
has them. In the hang with them the controller wrote 512 bytes past the end of a receive buffer.

The line `USB session end:` in `cicplay.log` (and `so far:` every 5 minutes) has the speed, the data and the transfers per
second, the CPU load, the minutes of streaming and the number of hangs. `USB at ... speed:` has the KB/s in and out every 5
seconds.

If the controller stops (`USB hangs` in `cicplay.log`), CarPlay switches the controller's list of transfers off and on once,
without ending the session. A hang that shows in the controller's registers and lists as all recorded ones did is acted on
after about 0.4 seconds, any other after two. If it does not take up its work again, or no
data moves within 2.5 seconds after it did, the session ends and CarPlay connects again. In cars such attempts have not got one of 7 hangs going again, so further steps within the session (halting the
controller, resetting it) are no longer tried. `CPLSET/usbfast.off` leaves out this step, too.

If that does not help (`the USB link is dead`), the session ends and the next Connect, automatic
or not, shows "Restarting USB..." while it switches the phone's port off and on, a second time for longer if needed
(up to about half a minute). Only then does it restart the CIC's USB driver `io-usb`, and only if the driver's program can
be opened: on some CICs `/sbin/io-usb` cannot be opened once the CIC runs, and ending it left USB dead, the CIC's own
iPod function included. Whether it could be restarted is logged at each wired session's start (`could be started again` /
`could not be started again`). If none of this helped, the status says one of two things. "Replug the iPhone, or
restart the CIC": the USB driver still runs, but the iPhone did not come back; replug it first. "USB is down, restart the
CIC": the USB driver is gone or does not answer, so only a restart of the CIC is likely to help. The next Connect tries
it all again as long as the iPhone is plugged in and not reported back. Whether the longer waits help is not proven: in the one log of a late removal, `io-usb` reported the
iPhone gone about 6 s after the port was switched, and had not reported it back when the wait of that version ended 1.2 s
later.

CarPlay connects again by itself at most 3 times in a row after such hangs, also when the hang ended with the iPhone
reported removed (also before CarPlay had seen the hang, if nothing had moved on USB for a second by then): then as soon
as it is back and the old picture is closed, but not if it was unplugged. The count starts again once a session has had
its picture for 5 minutes, however it ended.

Each USB hang is also recorded in `logs/usbhang.log` (and `usbhang.old`, 24 KB each at most), whether logging is on or
not, and collected with the logs: the state of the controller and its queues, its PCI configuration, sizes and times of the
last transfers, where in memory its receive buffers were, which 512-byte blocks of each the controller had written (`w` written, `-` not;
those after `|` are past the buffer's end) and whether it was submitted. No contents, names, serial numbers or network
addresses.

### USB at full speed (`CPLSET/usbfs.on`)

An experiment, off without the file, not yet tried in a car. The hangs are the high-speed controller's (EHCI). With this empty
file on the stick CarPlay hands the iPhone's port to the same chip's other controller (OHCI), and the phone comes back at 12
Mbit/s. That is little: at most 1216 kB/s by the USB specification, an estimated 850 to 1050 KB/s here, for picture and sound
together, where high-speed sessions in a car took 670 KB/s on average and over 1100 KB/s at times, about 200 of it sound.
So expect a softer or slower picture in motion. Whether iOS runs CarPlay at this speed is not known.

- At each wired Connect, once the phone is back in CarPlay mode and before anything else is opened. The port is only handed over
  if it is the one port in use: nothing may be plugged into the car's other USB port, which is never touched.
- If the phone is not back in 10 seconds, transfers fail before CarPlay is up, or the phone does not connect to AirPlay: high
  speed again, until the CIC's screen restarts. After a failure with no reason seen, full speed is tried once more at the next
  Connect. "Don't Trust" on the phone, or a phone that waits to be unlocked, does not count.
- `io-usb` is never restarted for a phone at full speed, and only its own port's power is ever switched.
- At the session's end the port goes back, and the phone shows up once more at high speed. If the CIC's screen restarts in
  between, that is done at the next Connect (or when Auto-open looks for a phone); unplugging the phone does it, too.
- The recovery from hangs above does not apply; a transfer that stands still for 5 seconds ends the session.
- The sound stays uncompressed (LPCM): compressed sound (AAC-LC) has only been written for wireless, and no log from a car
  shows it working.

`cicplay.log`: `full speed: EHCI port 0 (PORTSC ...) goes to OHCI 0 ...`, `Port Owner set`, `the companion has the port`, `the
iPhone is at full speed`, then `USB at full speed: ... KB/s`; else `full speed: the port is left alone: ...` or `full speed does
not work here (...)`, with the reason.

### Decoder stage times

`STAGET=1 tools/qnx630/build.sh cpl --out /cic-repo/build/stick-staget` builds a measuring stick: its DSP blobs also log, every
300 pictures, where the decode time goes (wall time, averages per picture in 0.01 ms). The normal build is unchanged.

```
avc: tm1 n120 B14000 d4600 e2000 r1600/300 f500 o300/200 x200
avc: tmp pump 10 12 15 fb ref 0 8x8 3400 intra 900
```

`tm0` pictures under 8000 bytes, `tm1` the others, `tm2` the longest one; `n` pictures, `B` bytes, `d` the decode time
without the conversion for the screen and the time handed to audio. Of it: `e` CABAC parsing, `r` reconstruction
(after the `/`: waiting for reference blocks), `f` deblocking, `o` writing the rows to memory (after the `/`: waiting),
`x` the rest. The `avc: tmc` line has the waits per picture (reference blocks, rows) for each of the three and the
cycles of one clock read; a wait costs two. The `avc: tmp` line has, of `x`, the time in `rgbout_pump` per picture for
each of the three, and the P macroblocks since the line before that the assembly P path handed to the C parser: `ref`
inter with more than one reference picture, `8x8` P_8x8, `intra` intra. `avc: nref` is logged when a stream's
`num_ref_idx_l0_active` (of its P slices) is first seen and when it changes. (The numbers above are only an example.)

Decoder optimisations still being measured are off unless their variable is `1` (each passed into the container by
`tools/qnx630/build.sh`, see `com/c64avc/scripts/dsp_build.sh`): `C64_OPT_SCAN` (faster start code scan of each
picture), `C64_OPT_L1P` (an L1P-friendlier order of the L2 code). For example
`STAGET=1 C64_OPT_SCAN=1 C64_OPT_L1P=1 tools/qnx630/build.sh cpl --out /cic-repo/build/opt-safe`.

### Display cadence measurement (`CPLSET/field50.on`)

A measurement mode, not for driving: with an empty file `field50.on` in the stick's `CPLSET/` (installed like
`nosvs.on`; a later stick without it takes it off again) and logging on, each Connect offers the iPhone a small
720x272 display (view area and safe area the same, the physical size unchanged) at `maxFPS` 50 whatever the frame rate setting
says. The picture is shown small, at the top of the screen and centred; the rows below it keep whatever was there.
`cicplay.log` then has a `field50: MEASUREMENT MODE` line with the offer, the `/info displays` sent and the phone's
screen `SETUP stream request (screen)`; the size the phone really sends is in the `video-dsp` `SPS:` line, its frame
rate in the `timing ring` lines (frames per 5 s). L1's set-up logs Carmine's display timing registers once (`field50:
Carmine display 0`, raw, and the fields if the register layout is the Fujitsu GDC one: refresh = dot clock /
((HTP + 1) x (VTR + 1)); `VDP` 479 confirms the layout).

With a measuring DSP blob (`STAGET=1`, above) `cicaalive.log` also gets, every 5 s while the DSP's stock display
engine (tvo) changes the picture it shows on its video port:

```
avc: fld n250 t5000 p5003 g11 u0 b 0 200 0 0 50 0 0
```

`n` changes of tvo's current picture record (two per displayed picture, see below), `t` the window in ms, `p` polls (one per 1 ms tick), `g` the longest gap
between two polls in 0.1 ms, `u` intervals not counted because a poll gap in them was over 3 ms, then the time between
two changes in bins of ms: `<=14 15-18 19-22 23-30 31-36 37-45 >45`. `n` is not a count of fields: the record changes
twice per displayed picture. The line above is from a car: 250 changes in 5 s are 25 pictures/s, on a 60 Hz field grid
(16.7 ms), where the changes come 1, 1, 1, 1 and 2 fields apart (200 in `15-18`, 50 in `31-36`) and the pictures stay
for 2-3-2-2-3 fields. The bins are accurate only
to about ±3 ms, and exact only when `g` is about 15 or less. A still screen fills the `>45` bin because the phone only
sends pictures when the screen changes, so measure with a moving screen (e.g. a moving map). On the current output
route this measures the DSP's video-port display cadence, not what reaches the screen, whose rate is in the `timing
ring` and flip lines. The `avc: output WxH into frame pitch P/P rows R, sizes Y/C/C` line (once per stream) gives vdd's
frame size: `Y` / 720 = 576 rows is PAL, 480 NTSC.

A measuring blob also logs, every 5 s of decoding, what handing the pictures to vdd (BMW's decoder task) and tvo costs:

```
avc: vw n125 avg29000 max42000 rdy6/7 held0 given125 q125/29000 e3 f0
```

`n` gaps from the end of a get-picture call with a picture to the next decode call, their average and maximum in µs;
`rdy` the lowest and highest number of pictures ready in tvo at both ends of the gaps; `held` pictures not reported to
vdd (only with `tvofree.on`, below), `given` pictures reported; `q` how many of the gaps began with the next picture
already sent, and the average of those; `e` get-picture calls that had no picture; `f` pictures reported by the 25-hold
valve (below; also in `given`). A gap also contains the wait for the phone's next picture, so `q` is closer to the wait
for a free tvo frame than `avg`, but it is only an upper bound: a picture counts as sent when the SH4 puts it in the host
ring, so `q` includes the rest of its way to the DSP. (The numbers are only an example.)

### Decoding without tvo's pace (`CPLSET/tvofree.on`)

An experiment, not for driving, and not yet tried in a car. CarPlay's picture goes to the screen over PCI, but the
decoder still reports every picture to vdd, which queues an unused frame to tvo. tvo takes 25 a second; once its queue
is full, the decoder waits for it, so the screen gets no more than 25 pictures/s. With an empty file `tvofree.on` in
the stick's `CPLSET/` (a later stick without it takes it off again) **and** a measuring DSP blob (`STAGET=1`), a picture
that went out over PCI is reported only while tvo has fewer than 3 ready. As a safety valve, after 25 withheld pictures
in a row one is reported all the same (should tvo have stopped for good, these fill its queue in the end). Any other
blob ignores the file. It is read at the start of each stream; `cicplay.log` then has a `tvofree: EXPERIMENT` line. Use
it with `field50.on` and a moving picture, and compare with a run without it. The `avc: vw` line needs decoding to go
on, so the withheld pictures are also logged at once, when their total in the stream reaches 1, 2, 4, 8, 16, 32, 64 and
then every 256:

```
avc: vh 32 rdy3 id819134e8
```

the total, the pictures ready in tvo, and the ID (hex) of the picture that vdd is not told about.

- Works: `held` is above 0, the flips go above 40/s at 720x272, `rdy` stays at 3 or below after the first line, and the
  backlog (`sent` - `decoded`) stays low. Do not judge by `q` alone.
- Does not work: the picture freezes within seconds of motion, the `avc: vh` lines stop at a fixed total (vdd may keep
  something for every picture it is not told about), `vonly.warn.stalled` in `cicaalive.log`, or `rgb.dsp.stalled` in
  `cicplay.log`. vdd's own error messages mostly do not show at the normal DSP debug level, so their absence says nothing.
- To recover, remove `tvofree.on` from the stick, plug it in, and reboot the unit. Removing the file alone takes effect
  only at the next stream session.

### Full screen from a smaller picture (`CPLSET/l1scale.on`, `res.txt`)

Experiments. A smaller picture is decoded and sent faster, but is shown small. `l1scale.on` tries to have it stretched to
the full screen by the CIC's own hardware. Both files are installed
like `nosvs.on`: a later stick without them takes them off again. Try them parked, with `logs.on`.

**`res.txt`** holds one size, `WxH` or `WxH@FPS`, for example `720x272` or `896x336@50`: the display offered to the
iPhone at the next Connect. Width 640 to 1280 in steps of 16, height 240 to 480 and even, FPS 10 to 60 (rounded down to a
step of 5). Without `@FPS` a size below 1280x480 gets 50; the rate replaces the setting. Anything else in the file is
ignored with a warning and the normal offer is made. The physical size stays the same, so sizes near the panel's 8:3
(720x272, 768x288, 800x320 nearly, 896x336, 960x360, 1024x384) are not distorted when stretched. `field50.on` alone still means
720x272 at 50; with `res.txt` too, that size is measured. Screen mirroring keeps its normal size. `cicplay.log` has a
`display size:` line; the size the phone really sends is in the `video-dsp` `SPS:` line.

**`l1scale.on`** holds one digit. It is read when CarPlay is opened, needs `res.txt` (or `field50.on`) to have any
effect, and does not stretch screen mirroring.

| Text | Meaning |
|---|---|
| `4` | the stretch by the sound and video processor (width) and the graphics chip's 2D engine (height), below. Tried in a car with `720x240`: it works, about 30 pictures/s; a picture takes the chip 5 to 6 ms. (The 15 ms on average that the log gave while streaming were mostly CarPlay's own waiting.) |
| `1` | the first try with the chip's up-scaler. Tried in a car: the picture was not enlarged. Only to compare. |
| `2` | retired: the up-scaler in the camera's mode. Tried in a car: centred, not enlarged. Now the same as `0`, with a line in the log. |
| `0`, empty or anything else | off (the last two with a warning in `cicplay.log`) |

**To test:** `4` in `CPLSET/l1scale.on`, `720x240` or, sharper, `800x320@30` in `CPLSET/res.txt`, `logs.on`. Only pictures
720 wide and 240 to 288 high, and 800x320, are stretched; any other size is shown as without the file. With 240 lines each
one is shown twice, evenly, and the least data is sent; with `720x272` 208 of the 272 lines are shown twice. With `800x320`
every two lines become three, the middle one half of each. It has not been tried in a car yet. It has 1.48 times the pixels
of `720x240`; the graphics chip is estimated to take 4.8 ms a picture. Without `@30` the phone is offered 50 pictures/s.
Offered 30 or fewer, each picture is kept on the screen for two of its refreshes (59.3 a second), for an even motion; that
costs about 17 ms of delay.

With `4` the picture is stretched from the first one on. There is no self-test any more: builds up to r1226a drew test
pictures for 3 seconds first, and found the same way right in the car each time. What the stretch needs, video memory and a
drawing context, is made at Connect, before the phone is there: two small drawings on memory that is not on the screen, about
20 ms in the model (`quad: ready after ... ms`). No drawing is shown before the chip has reported it done. The registers of
the reversing camera's capture are not touched.

Trouble that passes never brings the small picture: the last stretched one stays, and the drawing is tried again every 20 ms
until it, or a newer one, works. The small picture is left for these cases, each with a line in `cicplay.log`:

| Case | Until |
|---|---|
| the graphics chip hangs: 3 s without an end of the drawing, not idle once, nothing taken from its queue in the last 2 s of them; or its queue is full and stands still for 2 s | the CIC's second start after that |
| its surfaces, the drawing context or the chip's registers cannot be had | CarPlay is opened again |
| the chip, idle, leaves nothing in any part of video memory at the start | CarPlay is opened again |
| BMW's driver writes other commands than expected | CarPlay is opened again |
| while pictures are shown, at least 10 tries in a row and 3 s: drawings refused, nothing drawn, or the driver's lists too short | CarPlay is opened again |
| `h264blob.bin` does not widen the pictures (3 in a row): not of the same build | CarPlay is opened again |
| the CIC's screen restarted twice in the middle of such a drawing | the CIC restarts |

`cicplay.log` has:

- `quad: its colour is turned left by 8 bits`: how the small marker arrives by which the end of a drawing is seen. In a known
  order or not, all three possible ones are understood.
- `quad: a picture of 1280x320 drawn off the screen: done, ... ms`: how long the chip takes.
- `quad: ready after ... ms: pictures are stretched from the first one on`.
- `quad: not ready yet: the set-up waits for it`: CarPlay was opened before that; the first picture waits, 3.5 s at most.
- `quad: RESULT: OFF: ...` and `quad: GIVEN UP: ...`: the cases above.
- `quad: ...: this picture is not drawn, the last one stays, tried again`: at most every 5 seconds, with the number of tries.
- `quad: not in memory zone 1: another one is tried`: the chip was idle but had left nothing there. Not a hang.
- `quad: not done ... ms after it was sent` and the line after it: the chip's status, command error and count of list words,
  and what is in memory at the marker.
- `quad: memory plan 1 .. 4`: where its surfaces go. It needs 8.7 MB of video memory, or 6.7 MB if that does not fit, kept
  until the CIC's screen restarts. The menus' part of that memory (zone 2) is the last to be asked, and 4 MB must be left
  over in one piece, else it stays off. With `slog.txt`, `*** zone N: free:` lists all parts at that moment.
- `quad: ... pictures/s stretched | engine ... lock wait ..., held ... arrival-to-flip ... | SH4: ... | DSP: ...`: every 5
  seconds while it is used. `with wrong bytes`: six words of every tenth picture are compared with the source; one that is
  wrong three times in a row is shown all the same, and counted there.
  `held` is how long the CIC's own menus could not draw because of it, per picture; `SH4` the
  processor time of the thread that orders the drawings; `DSP` the time for converting a picture, widening included.
- `quad: the driver's list had no room for the copies, sent and begun again`: the CIC's own drawings had filled it. The
  picture is drawn all the same, unless `NOT DRAWN` is there.
- `configured again by the flip thread ... ms after enable 0`: how long the output was off in a switch between small
  and stretched, before the next picture could come.

**If something goes wrong.** Should the graphics chip hang on such a drawing, the CIC's screen can freeze until the CIC
restarts. Only when a hang has been seen, a small file is written to the hard disk, `/mnt/hbdebug/cpl/l1scale.test`, and
nothing more is given to the chip. At the CIC's next start the file is deleted and the picture stays small, so that CarPlay
can be used even if the chip should hang each time; at the start after that the stretch is tried again. No other event leaves
such a file: not a power loss or the ignition at any moment, not a crash. Files left by earlier builds, and one that was cut
off, are deleted and do not count. A stick without `l1scale.on` (or with `0` in it) deletes the file when CarPlay is opened.

If the CIC's screen restarts twice in the middle of such a drawing (each takes well under a millisecond), `4` does nothing
until the CIC has restarted fully. Other crashes do not count. The log tells at the next start of CarPlay which it was:
`quad: HmiMain ended before: ...`.

To undo everything, remove the files from the stick, plug it in, then restart the CIC yourself (an install that only
removes settings does not do it); the registers do not survive a restart.

## Uninstalling

Copy the contents of `out/cic_cpl-recovery.zip` to a FAT32 stick and plug it in: it removes only CarPlay's
directories (the plugin on the flash and `/mnt/hbdebug/cpl`) and reboots.

## Supported HmiMain builds

| HmiMain build                             | Date       | DSP image | Status |
| ----------------------------------------- | ---------- | --------- | ------ |
| `CIC_L6_Release B1108-520-0835C` Build 5  | 2008/08/25 | 2021600   | ❌     |
| `CIC_L6_Release B0903-500-0846A` Build 43 | 2008/11/10 | 2021600   | ❌     |
| `CIC_L6_Release B0909-500-0920E` Build 84 | 2009/05/27 | 2026684   | 🟡     |
| `CIC_L6_Release B1003-500-0947B` Build 51 | 2009/11/13 | 2026684   | 🟡     |
| `CIC_L6_1009 B1009-500-1019C` Build 91    | 2010/05/06 | 2356132   | ✅     |
| `CIC_L6_1009 B1009-500-1023AJ` Build 100  | 2010/06/09 | 2356132   | 🟡     |
| `CIC_L6_1009 B1009-500-1023B` Build 103   | 2010/06/14 | 2362232   | 🟡     |
| `CIC_L6_1009 B1009-500-1023BJ` Build 106  | 2010/07/01 | 2356132   | 🟡     |
| `CIC_L6_1009 B1009-500-1023C` Build 107   | 2010/07/01 | 2362340   | 🟡     |
| `CIC_L6_1103 B1103-500-1048A` Build 43    | 2010/11/26 | 2363004   | ✅     |
| `CIC_L6_1103 B1103-500-1049A` Build 44    | 2010/12/03 | 2363004   | 🟡     |
| `CIC_L6_1107 B1107-501-1121A` Build 11    | 2011/05/20 | 2363004   | ✅     |
| `CIC_L6_1107 B1107-501-1123B` Build 14    | 2011/06/06 | 2363004   | ✅     |
| `CIC_L6_1107 B1107-501-1123C` Build 15    | 2011/07/12 | 2363004   | 🟡     |
| `CIC_L6_1107 B1107-501-1123I` Build 23    | 2011/08/31 | 2363004   | 🟡     |
| `CIC_L6_1107 B1107-501-1123L` Build 32    | 2011/10/21 | 2363004   | 🟡     |
| `CIC_L6_1107 B1107-501-1123O` Build 38    | 2011/11/25 | 2363004   | 🟡     |
| `CIC_L6_1107 B1107-501-1123Q` Build 41    | 2012/01/12 | 2363004   | 🟡     |
| `CIC_L6_1107 B1107-501-1123S` Build 46    | 2012/04/05 | 2363004   | ✅     |
| `CIC_L6_1203 B1203-490-1135A` Build 68    | 2011/08/31 | 2363004   | 🟡     |
| `CIC_L6_1203 B1203-490-1143A` Build 72    | 2011/10/21 | 2363004   | 🟡     |
| `CIC_L6_1203 B1203-490-1215A` Build 105   | 2012/04/05 | 2363004   | 🟡     |
| `CIC_L5_1107 B1107-501-1121A` Build 12    | 2011/05/20 | 2363004   | 🟡     |
| `CIC_L5_1203 B1203-490-1207A` Build 77    | 2012/02/09 | 2363004   | 🟡     |

✅ supported, tested in a car · 🟡 supported, not tested in a car · ❌ not supported: update the CIC's software to a
supported build first

If your HmiMain or DSP image is not listed:

1. Plug the install stick (`com/instmenu`) into the running CIC and choose **Extract FS0** (on the main menu when
   the HmiMain build is not supported, else under **Config**). It changes nothing on the CIC and writes
   `CICVER/fs0.img` (raw copy of `/dev/fs0`) and the CIC's version files to `CICVER/` on the stick.
2. On a PC, extract `HmiMain` and `dvd_dm642.bin` from the dump:

   ```bash
   python3 cpl/tools/extract_fs0.py CICVER/fs0.img
   ```

3. Open an issue with `HmiMain`, `dvd_dm642.bin`, `CICVER/L6Version.txt`, `INSTMENU.TXT`, and your `plugin.log`. Do not share `fs0.img` itself:
   it contains private vehicle and owner data.

## Wireless

Wireless CarPlay needs a USB Wi-Fi + Bluetooth dongle with the Realtek **RTL8821CU** chip. Tested: TP-Link Archer
T2UB Nano. Other RTL8821CU Wi-Fi + Bluetooth dongles should work but are untested. Dongles with other Realtek chips
(RTL8811CU, RTL8812BU, RTL8188 and so on) are not supported.

## Button remapping (`CPLSET/buttons.txt`)

See [`CPLSET/buttons.txt`](stick/CPLSET/buttons.txt) on the USB stick. Defaults:

- **iDrive controller** (active while CarPlay is on screen and not under camera/PDC): `menu` (default `home`), `option` (`cic_home`), `media` / `cd` (`now_playing`), `radio` (`stock`), `tel` (`phone`), `nav` (`maps`), `back` (`back`), `knob` (turned: `knob`), `knob_press` (`select`), `tilt_up` / `tilt_down` / `tilt_left` / `tilt_right` (`pan`).
- **Steering wheel / center stack**: `mfl_voice` / `ptt` (`siri`), `mfl_tel` (`call`), `mfl_skip` (`skip`), `panel_skip` (`skip`), and on F-series wheels `mfl_wheel` / `wheel` (scroll wheel turned: `skip`, one track a flick), `mfl_wheel_press` / `wheel_press` (short push: `play_pause`), `mfl_wheel_hold` / `wheel_hold` (held 0.7 s or longer, sent on the release: `stock`, nothing).
- **Two-way inputs** (`mfl_skip`, `panel_skip`, `mfl_wheel`, `knob`) take `skip`, `knob` (CarPlay's knob, to scroll through lists and icons) or `stock`. `mfl_wheel_inverted=1` (default `0`) turns the scroll wheel the other way round (`skip`: up = next, down = previous; `knob`: the knob turns the other way); `mfl_wheel_up` / `mfl_wheel_down` set on their own are not swapped. Each direction can also have a single action of its own: `mfl_skip_next`, `mfl_skip_prev`, `panel_skip_next`, `panel_skip_prev`, `mfl_wheel_up`, `mfl_wheel_down`, `knob_left`, `knob_right`.
- **Single actions**: `stock` (pass through to CIC; nothing at all for `back`, `knob`, `knob_press`, `tilt_*`, `mfl_wheel_hold` and for one direction of an input CarPlay uses), `home`, `back`, `select` (the knob's push), `knob_left` / `knob_right` (one step), `pan` (`tilt_*` only), `cic_home` (leave CarPlay to CIC Main Menu), `maps`, `now_playing`, `phone`, `music`, `siri`, `play_pause`, `play`, `pause`, `next`, `prev`, `call` (answer/end active call even when hidden, else CarPlay Phone), `call_only` (answer/end calls, else stock CIC), `call_accept`, `call_end`, `mute`.

The skip keys and the scroll wheel are CarPlay's alone while it can act on their actions (the car does not react to them then), and the car's otherwise: `skip` and the other media actions need CarPlay audio to be the source, `knob` and most others need CarPlay on screen.

The scroll wheel as the iDrive knob: `mfl_wheel=knob`, `mfl_wheel_press=select`, `mfl_wheel_hold=back`.

If `CHmiApplicationManager` cannot be resolved at runtime, `menu` and any `cic_home` binding stay stock CIC so you cannot be stranded without a CIC Main Menu button.

## Dark mode

**Apple CarPlay > Settings > Dark mode** sets when CarPlay is dark. The row shows the choice ("Dark mode: Never") and
opens a page of four BMW radio buttons, the chosen one marked. A choice applies at once; only in a session that began
with "Never" it applies from the next Connect. It is kept in `/mnt/hbdebug/cpl/dark.txt`, which the installer never
touches; if it cannot be written, the mark stays on the choice before.

- **Never** (default): CarPlay looks as it did without this setting.
- **With lights on**: while the dipped beam is on, also in daylight when it rains.
- **At night**: by the car's own day / night signal, which the CIC's map follows when its colours are automatic. A car that does not send it gets "With lights on".
- **Always**.

"With lights on" and "At night" need the car's signals. The line under the choices shows what the car says now.

## Settings on the CIC (Settings button)

![The Settings page (emulator)](docs/img/settings.png)

The CarPlay page has four buttons, Connect, Disconnect, Phones and **Settings**, then a blank line and the status line
("Waiting" while there is nothing else to say). Settings' rows are BMW's own checkboxes, which a push
switches on or off, and rows that show their value and open a page of BMW's radio buttons. Back goes to the CarPlay page:

| Row | In `/mnt/hbdebug/cpl` | Takes effect |
| --- | --- | --- |
| Logging | `logs.on` (on) | `plugin.log` and `cicplay.log` at once, also during a session; the other logs from the next Connect |
| Auto-open | `autostart.off` (off) | at once |
| Dark mode | `dark.txt` | see [Dark mode](#dark-mode) |
| Driver's side: Left, Right | `settings.txt`: `drive` 0, 1 | from the next connection |
| Send car position to iPhone | `gps` 1 (default), 0: the iPhone is not told that the car has a position | from the next connection |
| Frame rate: 10, 15, 20, 25 (default), 30 fps | `fps`, the highest offered to the iPhone (5..60 in steps of 5) | from the next connection |
| Charging by cable: Off, 100, 500 (default) mA | `charge_ma` 0..500, the current offered to a wired iPhone; worth trying lower if the link drops after connecting | from the next connection |
| Disconnect delay: 0 to 30 s, 5 by default | `offdelay_s`, from the car switched off to CarPlay's disconnect | at once |
| CIC messages over CarPlay | `popups` 0 (default), 1, see [below](#cic-messages-over-carplay) | after a restart of the CIC |
| Reconnect now (Connect without a session) | | ends the session and connects the same phone again, with the new settings |

`settings.txt` is written beside the old one and renamed, lines of other keys stay, and a missing or impossible value is
the default. It also has `name`, the car's name on the iPhone (`BMW`; 1 to 31 ASCII characters), which no page changes yet.
The files of earlier versions (`maxfps.txt`, `drive.txt`, `charge.txt`, `offdelay.txt`, `popups.on`, `name.txt`) are taken
over at the first start and deleted once `settings.txt` has been read back with them. While an experiment's `res.txt` or
`field50.on` is there, which bring a frame rate of their own, the Frame rate row says so instead of a number. The rows
and pages are in `cpl_settings_hmi.h`; CPPlugin.so hands actions 700 to 739 on without knowing them, so a new one needs
no change on the flash.

The tick is how the setting really is: if its file cannot be written or removed, the setting and its tick stay as they
were and the line under the rows says "Not saved". If auto-open cannot run, its row says why: "Auto-open (crash)",
"(noHMI)", "(noUSB)" or "(pause)"; after a crash and while paused its tick is off. Auto-open, the
driver's side and the disconnect delay are also in the install menu's **Config**. A later install changes none of these.

The page is a plain RHMI state. Its rows are `checkbox` components: `model` is a `raBoolModel` (the tick, sent with
`PluginApp::updateModel(unsigned, bool)`), `textModel` the text. HmiMain does not move the tick when a row is pushed, it
only shows the model. The blank line and the "Not saved" line are labels with property 2 (selectable) off, as in BMW's own
pages, so the knob passes over them. The page's title is its hmiState's `textModel`, so it can be translated, with the English title in
`text`. The texts and ticks come from libcicplay.so, which the Settings button loads as Connect does; should HmiMain lack
that `updateModel`, a row that is on has a `*` before its name.

## CIC messages over CarPlay

**Settings > CIC messages over CarPlay** lets the CIC's own popups (Check Control messages, "Ignition switched on!", an
incoming call) show over CarPlay. Off by default; a change applies after the CIC has restarted. While it is on and a
CarPlay session is on screen:

- HmiMain's menu layer stays shown above the CarPlay picture, so its popups draw over it.
- Page 410 is put in the stock TerminalUI's whole-screen mode (`TERMINALUI_FULLSCREEN`, RHMI property 13 of the
  terminalUI component), so HmiMain draws no left column, title, status bar or split-screen tab around it.
- In that mode the stock TerminalUI background (`CPeerL6ToolTUIBackground`) would draw two side panels over CarPlay.
  The plugin hooks that class's vtable in HmiMain's writable data (no code is patched) so that it neither loads nor
  paints them. HmiMain calls these methods through the class's second base, so both parts of the vtable group are
  hooked; before writing, the plugin checks every entry and the thunks' targets, and leaves everything as it is if
  one does not match. Tried in a car on B1107-501-1121A; the layout is the same in B1107-501-1123C, B1107-501-1123S,
  B1203-490-1135A and B1203-490-1215A.
- MENU then reaches the page too and does what `buttons.txt` says (default `home`); `option` (`cic_home`) leaves.

Off, none of this runs and nothing of HmiMain is hooked.

## Languages

The CarPlay page follows the language set on the CIC: the button labels, the settings page with its title and the
status line are shown in English, German, French, Italian, Spanish, Dutch, Portuguese, Polish, Russian (any other language:
English).
CPPlugin.so looks once a second, and when the page opens, at which language HmiMain shows its own menus in, so a
language that is known late or changed shows up while the page is open. It finds this through HmiMain's exported symbols
(`TextDatabaseSubsystem::m_pInstance` and the vtables of the objects behind it), not by address, and checks the objects'
classes before reading; the layout behind them was checked on B1107-501-1123S only. If it is not found,
CPPlugin.so uses the RHMI data model `mmi.language`, read like `vehicle.location` and asked for when the page opens, on
Connect and on Settings and its rows until the CIC has sent it once. Texts go to the CIC as UTF-16, so accents and
Polish letters come out right (should HmiMain lack the functions for that, as Latin-1, with the Polish letters written without their accents).

The English texts are in `src/cic/cpl_messages.h`, their translations in `src/cic/cpl_i18n.h`. CPPlugin.so (NOR flash)
holds only the button labels and the idle status "Waiting"; every other text is translated by libcicplay.so, so a status
shown before libcicplay.so is loaded (for example "Corrupt Install") stays English. `plugin.log` is always English and
records both language numbers and every request, answer and page update.

## Phones

**Apple CarPlay > Phones** lists the phones paired for wireless CarPlay, in the order they are called: the main phone (if one is chosen), then the one used last, then the rest. Press a phone to connect it now, make it the main phone or remove it; "Add a phone" calls nobody until a new one has paired.

![The Phones page with the default icon (emulator, invented names)](docs/img/phones.png)

Each phone is a row with a phone icon and its name; up to 16, all that the Bluetooth stack keeps. "(main)" marks the main phone, "(last)" the one used last if it is another; a long name is shortened so that these stay readable. The icon is drawn by `tools/phone_icon.py` at build time; on a CIC that cannot show it the rows have only their text, and on one that cannot hide the unused rows the page is a plain list. It can be [your own](#your-own-icon-cplsetphonepng).

With another phone connected, the button is **Switch to this phone**: the session ends, everything of it closes, then only the chosen phone is called (the others are kept out meanwhile), and the status line says "Switching to ...". The list marks the connected phone, and the one being called. If the new session cannot start, the status line gives its reason ("Invalid Certificate"). If the phone does not answer within a minute, or the closing or the dongle fails, the status line says so and nothing is connected; Disconnect stops it at any time. An iPhone on the cable always comes first: the button then says to unplug it, and the running session stays. (Not yet tried in a car.)

 A phone that is removed must also forget the car before it can pair again. The list is `/mnt/hbdebug/cpl/state/bt_bonds.txt`. By cable the phone that is plugged in is used.

### Your own icon (`CPLSET/phone.png`)

To have another picture before the names, put it on the stick as `CPLSET/phone.png` and install. (Building the stick yourself: `cpl/stick/CPLSET/phone.png` goes onto it, is git-ignored and is left out of the release zip.)

- **Format:** PNG, 8-bit RGBA (with transparency), not interlaced, under 32 KB, 16 to 48 pixels each way.
- **Size:** 40 x 40 is best, white on transparent. Leave the upper 10 lines empty and draw in the lower 30: the CIC puts the picture a little higher than the text, and the frame around the chosen row cuts off its first lines.
- **When:** after the restart at the end of the install; the CIC reads it once, when Phones is first opened.
- It stays through later installs from a stick without `CPLSET/phone.png` (on the car it is `/mnt/hbdebug/cpl/phone_own.png`, apart from the default `phone.png`). A file that is no such PNG is not used: `CPLINSTALL.TXT` or, with logging on, `plugin.log` says why, and the icon from before or the default is shown.
- **Back to the default:** an empty file `CPLSET/phone.default` on the stick at an install. Delete it before you install an icon of your own again. Uninstalling removes both.

This project ships no Apple artwork. You are responsible for having the right to use the image you put there.

## Android Auto on the same CIC

CarPlay and Android Auto (`../aa/`, installed by its own stick) can be used one after the other without a CIC reboot.
Only CarPlay does anything for this; Android Auto is used as it is. Each plugin links its own patched DSP image over
the car's `dvd_dm642.bin` (a link in RAM, `dspload on`), and both hook the same steering-wheel keys.

- **DSP image.** CarPlay's `dspload on` removes Android Auto's link before it links its own image (the DSP is then
  rebooted, as in the first session of a boot). When Android Auto is installed (`/mnt/hbdebug/aap/dvd_dm642_aa.bin`
  exists), every CarPlay session removes its own link when it ends (`dspload release`, no DSP reboot), because
  Android Auto's `dspload on` links only over the stock image. So with both installed, each CarPlay session starts
  with a DSP reboot; with CarPlay alone the link stays for the whole boot, as before.
- **Steering-wheel keys.** CarPlay hooks its keys when a session starts and gives them back when it ends; Android
  Auto hooks the skip keys and the voice key at its first Connect of a boot and keeps them. A CarPlay session that
  finds Android Auto's hook goes in front of it: what CarPlay does not take goes on to Android Auto's hook (which
  gives it to the CIC), and at the end of the session the key goes back to Android Auto's hook. For the voice key
  CarPlay needs the CIC's own handler, which it remembers in `/mnt/hbdebug/cpl/ptt_stock.bin`: CPPlugin.so reads it
  when it is loaded at boot (before Android Auto's autoconnect can hook the key) and any session that finds it free
  writes it too.
- **Video and the stop file.** CarPlay has its own ring `/cpl_live` and stop file `/dev/shmem/cpl.live.stop`; Android
  Auto's `/cicaa_live` is only looked at. CarPlay does not start its `cicaalive` or relink the DSP while Android Auto's
  `cicaalive` reads `/cicaa_live`.

Known limitations (Android Auto itself does not check for CarPlay):

- Do not start Android Auto while a CarPlay session runs (e.g. wireless CarPlay and an Android phone plugged in):
  Android Auto would find CarPlay's DSP link and the video route in use. End the CarPlay session first (Disconnect, or
  the phone gone).
- If Android Auto's first Connect of a boot falls inside a CarPlay session, Android Auto has no steering-wheel keys
  until the next CIC reboot (it tries to hook them only once).
- The voice key goes to Siri while Android Auto's hook is in the entry only if the CIC's handler is remembered
  (normally from the boot itself, see above; `plugin.log`: `voice key: HmiMain's handler remembered`). If it is not,
  the voice key starts BMW voice control during CarPlay in that boot. The skip keys do not need this.

## Troubleshooting

- **No call or Siri audio (voice connection refused):** open an issue with `CPLINSTALL.TXT` from the stick.

## Licence

GPL-3.0 (`LICENSE`), except `src/dsp/` (cicaalive and dspload, AAPlugin's code with our changes: PolyForm
Noncommercial 1.0.0, `src/dsp/LICENSE.md`). The third-party components are in `../NOTICE`.

## Credits

**Based on LIVI by Lasse Heitgres (https://github.com/f-io/LIVI)**, through
[xcertplay](https://github.com/shilapi/xcertplay) (GPL-3.0, by shilapi) and
[DiPlay](https://github.com/shihabal3amri/DiPlay) (GPL-3.0, by shihabal3amri), whose receiver this is a C port of.
Android Auto side and the CIC groundwork: [josemalm32/bmw-cic-androidauto](https://github.com/josemalm32/bmw-cic-androidauto)
(PolyForm Noncommercial). Details and the open licensing items: [../NOTICE](../NOTICE), sections 9 and 10.

## References

- [DiPlay](https://github.com/shihabal3amri/DiPlay) (GPL-3.0): CarPlay for BYD Android head units. The AirPlay
  pairing (`src/airplay/ap_pairing.c`, `ap_crypto.c`), the timing channel (`ap_ntp.c`), the audio streams
  (`ap_audio.c`), the receiver identity (`ap_identity.c`) and the local MFi authentication (`src/mfi/mfi_local.c`)
  follow its implementation.
