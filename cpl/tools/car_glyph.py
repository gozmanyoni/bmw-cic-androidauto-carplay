#!/usr/bin/env python3
"""Draw this project's own car (front view, black on transparent), for make_oem_icon.py --input. The published builds use
it: the SF Symbols glyph make_oem_icon.py downloads by default is licensed for Apple platforms only. Needs Pillow.

Usage: python3 cpl/tools/car_glyph.py OUT.png
"""
import sys

from PIL import Image, ImageDraw

INK, CLEAR = (0, 0, 0, 255), (0, 0, 0, 0)


def draw():
    im = Image.new("RGBA", (1024, 1024), CLEAR)
    d = ImageDraw.Draw(im)
    d.polygon([(300, 220), (724, 220), (830, 480), (194, 480)], fill=INK)            # cabin
    d.polygon([(345, 280), (679, 280), (745, 450), (279, 450)], fill=CLEAR)          # windscreen
    d.rounded_rectangle((120, 450, 904, 740), 90, fill=INK)                          # body
    for x in (150, 744):
        d.rounded_rectangle((x, 690, x + 130, 850), 36, fill=INK)                    # wheels
    for x in (190, 734):
        d.ellipse((x, 535, x + 100, 635), fill=CLEAR)                                # headlights
    d.rounded_rectangle((390, 590, 634, 640), 25, fill=CLEAR)                        # grille
    return im


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    draw().save(sys.argv[1])
