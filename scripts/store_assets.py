#!/usr/bin/env python3
"""Makes the images the Pebble appstore asks for, in dist/store/ (not in git).

    python3 scripts/store_assets.py

- icon-80.png and icon-144.png: the launcher icon's bus (menu_icon.py),
  enlarged 3x and 5x with sharp pixels, centred on a white square.
- screenshot-<watch>-<name>.png: the framed screenshots in docs/images/
  (emery) and docs/images/flint/ (Pebble 2 Duo) with their 6 px border
  (add_border.py) cut off again, back to the watch's own size.

Uses only the standard library.
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import add_border  # noqa: E402
import menu_icon  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "dist", "store")
SCREENSHOTS = ["home", "stop", "nearby", "search", "more"]
BORDER = 6
# Each watch: where its framed screenshots are, and its screen size.
WATCHES = {
    "emery": (os.path.join(ROOT, "docs", "images"), (200, 228)),
    "flint": (os.path.join(ROOT, "docs", "images", "flint"), (144, 168)),
}
WHITE = (255, 255, 255, 255)


def icon(size, scale):
    bus = menu_icon.enlarge(menu_icon.draw(), scale)
    offset = (size - len(bus)) // 2
    if offset < 0:
        raise ValueError("icon %d is smaller than the bus at scale %d" % (size, scale))
    square = [[WHITE] * size for _ in range(size)]
    for y, row in enumerate(bus):
        for x, px in enumerate(row):
            if px[3]:
                square[y + offset][x + offset] = px
    return square


def unframe(src, dst, watch):
    width, height, channels, rows = add_border.decode(src)
    if (width - 2 * BORDER, height - 2 * BORDER) != watch:
        raise ValueError("%s is %dx%d, not a framed %dx%d screenshot" % ((src, width, height) + watch))
    border = set()
    for y, row in enumerate(rows):
        for x in range(width):
            if x < BORDER or x >= width - BORDER or y < BORDER or y >= height - BORDER:
                border.add(bytes(row[x * channels:(x + 1) * channels]))
    if len(border) != 1:
        raise ValueError("%s's outer %d px aren't one solid colour" % (src, BORDER))
    inner = [row[BORDER * channels:(width - BORDER) * channels] for row in rows[BORDER:height - BORDER]]
    add_border.encode(dst, watch[0], watch[1], channels, inner)


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    for size, scale in ((80, 3), (144, 5)):
        path = os.path.join(OUT, "icon-%d.png" % size)
        menu_icon.write_png(path, icon(size, scale))
        print(path)
    for watch, (folder, size) in WATCHES.items():
        for name in SCREENSHOTS:
            path = os.path.join(OUT, "screenshot-%s-%s.png" % (watch, name))
            unframe(os.path.join(folder, name + ".png"), path, size)
            print(path)
