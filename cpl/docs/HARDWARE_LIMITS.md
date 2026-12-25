# CIC video hardware and the frame-rate ceiling

Research notes (December 2026) on how fast CarPlay video can be shown on the CIC HIGH. Facts are marked with
their source; anything else is an estimate. What cars have shown since is under "Measured in cars".

## The path

```
iPhone H.264 ──► SH7785 (SH-4A, 594 MHz, QNX)  PCI host + arbiter
                    │ PCI 32-bit, 33 MHz (the DM642-500 supports nothing faster)
        ┌───────────┴───────────────────────┐
  TI DM642 @ 500 MHz (PCI master)      Fujitsu MB86297 "Carmine" (PCI target only, 32-byte FIFO)
  c64avc decode → UYVY → PCI write ──► VRAM ──► layer L1 ──► 1280x480 LVDS ──► CID
        │ video port (BT.656 PAL, stock DVD "tvo")
        └──────────────► Carmine capture ──► L1  (inferred wiring)
```

## Facts

| Fact | Source |
|---|---|
| Host CPU is an SH7785 | `cpl/src/net/cp_cycles.h:4,9` |
| Graphics chip is the Carmine MB86297 (PCI 10cf:202b) | `cpl/src/cic/rgb_mailbox.c:27-28` |
| Carmine is a PCI target only, with a 32-byte bidirectional FIFO and linear bursts | MB86297A hardware manual, PCI interface chapter |
| L1 is the only layer that shows YCbCr or capture | MB86297A manual, L1 control register (L1CS) |
| Carmine's 2D engine turns a 32-bit fill colour 0xAARRGGBB into 0xRRGGBBAA in memory while MDR0.CO (bit 24) is 0, which is how BMW's driver leaves it (0x80010300); with CO = 1, as the driver sets it for a stretched blit, words are copied as they are | MB86297A manual, MDR0 and FC registers; MDR0 in the car's register dump; not read back from the car yet |
| Carmine RGB capture: at most 840 valid pixels per line; BT.656 capture follows 525/625-line timing | MB86297A manual, RGBHEN note and §8.6 |
| DSP core is 500 MHz (timer runs at CPU/8; the code counts 62.5 per µs) | SPRS200N Table 2-1; `com/c64avc/shim/shim_image.h:57-58` |
| The –500 DM642 runs PCI at 33 MHz only and EMIF at 100 MHz (800 MB/s peak) | SPRS200N p.6, p.31 |
| PLL multiplier is fixed by board pins (x1/x6/x12); 500 MHz is already 41.67 MHz × 12, the top of the range | SPRS200N Tables 5-12, 5-13 |
| PCI master: up to 64K−1 bytes per transfer, 16-word (64 B) FIFO, the port's own DMA moves the data | SPRU581C Table 1, §8.1 |
| Each 40 KiB segment is chained from the master-complete interrupt | `com/c64avc/shim/pcim.c:208-256` |
| Typical P-picture decode 43-49 ms, peaks up to ~150 ms | `cpl/src/cic/cpl_paths.h:67-68` |
| Output transfer ~35 ms per picture, ~40 MB/s | `cpl/src/dsp/cicaalive/live.inc:30`, `com/c64avc/shim/rgbout.h:91` |

## USB (the wired iPhone)

The controller is an NXP ISP1562 (PCI 1131:1562, an EHCI and two OHCIs), driven by BMW's `io-usb`. The EHCI stops during
streaming. Measured in cars:

| Build | Streaming | Hangs |
|---|---|---|
| before the stretch | about 13 min | 6 |
| the first with the stretch | 12.8 min | 5 |
| r1225b, the CIC's PCI settings | 2.0 and 1.2 min | 1 and 0 |
| r1225b, cache line size 32 bytes, latency timer 128 | 0.8 min | 1 |
| r1226a, 800x320 | 4.3 min | 0 |
| 2026.12.25, 800x320 and 1280x480 | 0.4, 0.5 and 0.8 min | 0 |
| 2026.12.25.2, 800x320 | 1.0 and 1.4 min | 0 |

The last three lines, 8.4 minutes in 6 sessions, are no proof that the hangs are gone: at about 0.4 a minute that happens by luck in
roughly 1 of 29 cases, and CarPlay was on the screen for only about 2.5 of the last 4.1 minutes. The stretch is not shown to be the cause, and those PCI settings are no cure. In the recorded hangs the frame counter
still runs, a bulk receive is partly filled, and at least one bulk send is ready but not fetched. In the last one the
controller had also written 512 bytes past a receive buffer's end. Disproved as causes: transfers of four packets or more
(it hangs with 2048 bytes at most, too), and the data buffering that register `6C` of the ISP1564 controls (nothing
changed). Attempts to get it going without the port (its lists off and on, halt, reset without the ports) moved no data in
any of 7 hangs.

- High speed, r1225b: 671 KB/s in on average over 50 windows of 5 seconds, one in ten above 1004, at most 1133.
- Should the hangs return, an idea that was written but never driven: hand the iPhone's port to the chip's other controller
  (OHCI), which does not have the fault, at 12 Mbit/s. That is 1216 kB/s at most, an estimated 850 to 1050 KB/s here, so less
  picture. The code is in the history, at commit be29317 (`usbfs.on`).

## Measured in cars

| Picture | Offered | Decoded, in motion | Shown | Waiting for the decoder | Logs |
|---|---|---|---|---|---|
| 1280x480 | 25 | 21-23 a second | the same | up to 11 pictures, 155-586 ms late (67-85 ms when it keeps up) | four drives, 2026.12.16 and 2026.12.19 |
| 800x320, stretched | 30 | as sent | 25.5-30.1, median 27.3 | at most 3; median 82 ms, at most 114 | r1226a, 4.3 min, 2 of about 6300 pictures dropped |
| 800x320, stretched | 30 | not evaluated | 26-29 in motion, less on a quiet screen | arrival to screen 70-100 ms on average | 2026.12.25, 2026.12.25.2 |
| 720x240, stretched | 50 | 43-46 (median sent: 38 in r1224p, 46 in r1225b) | about 30 | up to 25 pictures at times; 90-330 ms late on average | r1224p, r1225b |

The picture modes (`cpl/README.md`) come from these: 1280x480 at 20, 800x320 at 30, 720x240 at 30, too:
the panel's 59.3 pictures a second leave no even step between 30 and 60. 1280x480 at 20 was on
the screen for only about 7 seconds (2026.12.25), about 18.5 a second in the one steady stretch: too short to count as measured.
720x240 at 30 has not been seen in a car yet.

The stretch was ready 188 ms (2026.12.25) and 1211 ms (2026.12.25.2) after its start and never fell back to the small picture. One
picture was not drawn at once, because the graphics chip's queue was full.

## Ceilings (estimates; fps is the slowest stage, because decode and output overlap)

| | Decode today (~9-10k cycles/MB) | Decode at ~5k cycles/MB | PCI full frame, today / best (~80 MB/s) | Ceiling |
|---|---|---|---|---|
| 1280x480 (2400 MBs, 1.23 MB per frame) | 20-23 fps | ~35 fps | 30 / ~65 fps | ~21 fps today, 30-35 after work; 60 only for near-static screens |
| 960x360 (1350 MBs, 0.69 MB per frame) | ~38 fps | ~60 fps | 54 / ~115 fps | ~38 fps today, ~55-60 possible |

Only changed rows are sent over PCI, so mostly static screens (menus) already beat the full-frame PCI figure.
Decoding is the binding limit at both sizes; PCI becomes the limit once decoding passes ~30 fps at 1280x480.

## Options, best first

1. **Profile the decoder** (software only, low risk, high effort): time each stage with `htime`; look for
   cache stalls, QDMA waits and the L2 code re-copies after the DSP is handed to audio. Target ~5k cycles/MB
   (TI's own C64x+ Main-profile decoder needs ~13.5k on hard D1 content, so c64avc is already competitive).
2. **Ask the iPhone for a smaller picture** (low risk, softer image): ~1.7x less work on both decode and PCI.
   Open question: can the screen route scale it? Carmine's up-scaler works on L1 when the picture is read from video
   memory (MB86297A manual 8.4.3; only reduction happens before the capture writes to it), but its factors are in the
   capture unit's registers and the manual only describes it with L1 in capture mode. Neither normal
   mode nor capture mode with the capture off enlarged anything in a car. What works does without it: the DSP widens
   each row to 1280, Carmine's 2D engine makes 480 lines of it by copying each to one or two lines, the
   picture modes Balanced and Smooth (`cpl/README.md`, "Full screen from a smaller picture"). In a car this showed 720x240 on
   the full screen at about 30 pictures/s; the copies take 5 to 6 ms (measured off the screen). The 15 ms while streaming that this text
   gave before were mostly the wait for them, not the copies. For 800x320 a picture took 7 to 10 ms on average in a car, waiting included, 42 at most (as a filtered texture, 640x480 pixels of 32 bit
   took 45 to 48 ms; a fill of the same size 3 to 4 ms). Without it a narrow picture is centred.
3. **Faster PCI** (medium risk, only worth it once decode is faster): master-write straight from L2, raise the
   PCI transfer priority (TRCTL PRI/PALLOC, shared with BMW's IPC, so audio or video EDMA can starve), check the
   latency timer. `PCIM_SEG_TIMING` class 5 in `pcim.c` already compares host-RAM vs VRAM writes, which
   tells whether Carmine or the DSP side is slow. Expected 40 → 70-90 MB/s.

Not worth it:
- **Overclocking:** the multiplier is set by board pins (needs another oscillator), the –500 part at 1.2 V is
  out of spec above 500 MHz, and the timer, audio and PCI timing assumptions all move.
- **The video-port route:** it skips PCI, but Carmine's capture accepts PAL/NTSC 656 timing and ≤840 px lines,
  so it cannot carry 960- or 1280-wide pictures.

## Measure first

With logging on, in each picture mode, on a static menu and while panning the map, compare:

- frames from the phone (`timing screen`, `ap_screen.c`);
- frames into the ring (`timing ring`, `video_dsp.c`);
- decoded / skipped, conversion and PCI time, flips per second (`rgb_route.c`);
- in the DSP log (dbglvl ≥ 10): `avc: out … dec avg/max` and `rgb: out … pci us KB/s`, which give the real
  cycles per MB and PCI MB/s;
- with `vlead_ms.txt` = 0, the CLKBLK line's pictures shown per second, to test whether the stock video
  service's PAL frame pool caps output at 25 or 50 fps.

Still unknown on the real car: PCI clock as configured, VRAM size, CID refresh rate (computable from Carmine's
display timing registers), and the exact video-port wiring.

## Sources

- TI TMS320DM642 datasheet (SPRS200N): https://www.ti.com/lit/ds/symlink/tms320dm642.pdf
- TI C64x PCI reference guide (SPRU581C): https://www.ti.com/lit/ug/spru581c/spru581c.pdf
- Fujitsu MB86297A Carmine hardware manual: https://www.farnell.com/datasheets/1915136.pdf
- TI e2e, DM64x PCI bus-master throughput: https://e2e.ti.com/support/processors-group/processors/f/processors-forum/6248/dm64x-pci-bus-master-throughput
- QNX devg-carmine driver: https://qnx.com/developers/docs/6.4.0/neutrino/utilities/d/devg-carmine.so.html
