"""Cuts a 6x2 piece sheet into 12 transparent PNG sprites.

Usage: python -I slice_sheet.py <sheet> <out_dir> [--background light|dark] [--order a,b,c,d,e,f]

Row 1 = white pieces, row 2 = black pieces. --order names the six columns from left to right
(default: pawn,rook,knight,bishop,queen,king, the order of source_sheet.webp).
--background says what is around the figures: "light" (white / light gray checkerboard,
the default) or "dark" (black).
"""
import argparse
from collections import deque
from pathlib import Path

from PIL import Image

MIN_GAP = 12                # empty columns needed between two figures
PADDING = 6
MIN_ISLAND_SHARE = 0.01     # opaque blobs smaller than this share of the figure are specks
COLORS = ["white", "black"]
DEFAULT_ORDER = "pawn,rook,knight,bishop,queen,king"

DARK_BACKGROUND_MAX = 6     # dark sheet: every channel at most this
LIGHT_BACKGROUND_MIN = 200  # light sheet: every channel at least this...
LIGHT_BACKGROUND_SPREAD = 14  # ...and nearly gray (channels close to each other)
FRINGE_MIN = 105            # light sheet: grayish pixels between the outline and the background
FRINGE_SPREAD = 24
FRINGE_PASSES = 3


def make_background_test(kind):
    if kind == "dark":
        return lambda pixel: max(pixel[:3]) <= DARK_BACKGROUND_MAX
    return lambda pixel: min(pixel[:3]) >= LIGHT_BACKGROUND_MIN and max(pixel[:3]) - min(pixel[:3]) <= LIGHT_BACKGROUND_SPREAD


def find_runs(flags, min_gap):
    runs, start, gap = [], None, 0
    for index, flag in enumerate(flags):
        if flag:
            if start is None:
                start = index
            gap = 0
            end = index
        elif start is not None:
            gap += 1
            if gap >= min_gap:
                runs.append((start, end))
                start, gap = None, 0
    if start is not None:
        runs.append((start, end))
    return runs


def touches_transparency(pixels, x, y, width, height):
    for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
        if not (0 <= nx < width and 0 <= ny < height) or pixels[nx, ny][3] == 0:
            return True
    return False


def remove_background(sprite, is_background):
    """Makes transparent only the background pixels connected to the border, so pixels of the
    same color inside a figure (white robes, black pieces) stay opaque behind the outline."""
    sprite = sprite.convert("RGBA")
    pixels = sprite.load()
    width, height = sprite.size
    seen = [[False] * height for _ in range(width)]
    queue = deque()
    for x in range(width):
        queue.extend([(x, 0), (x, height - 1)])
    for y in range(height):
        queue.extend([(0, y), (width - 1, y)])
    while queue:
        x, y = queue.popleft()
        if not (0 <= x < width and 0 <= y < height) or seen[x][y]:
            continue
        seen[x][y] = True
        if not is_background(pixels[x, y]):
            continue
        pixels[x, y] = (0, 0, 0, 0)
        queue.extend([(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)])
    return sprite


def remove_enclosed_background(sprite, is_background):
    """Background seen through closed gaps (between an arm and the body, between the legs) is not
    connected to the border. Only safe for the black pieces: no part of them is light gray."""
    pixels = sprite.load()
    width, height = sprite.size
    for x in range(width):
        for y in range(height):
            if pixels[x, y][3] and is_background(pixels[x, y]):
                pixels[x, y] = (0, 0, 0, 0)
    return sprite


def remove_light_fringe(sprite):
    """On a light sheet the black outline fades into the background through gray pixels; left in
    place they would draw a pale ring on a dark square. Removes them from the outside in."""
    pixels = sprite.load()
    width, height = sprite.size
    for _ in range(FRINGE_PASSES):
        to_clear = []
        for x in range(width):
            for y in range(height):
                red, green, blue, alpha = pixels[x, y]
                is_grayish = min(red, green, blue) >= FRINGE_MIN and max(red, green, blue) - min(red, green, blue) <= FRINGE_SPREAD
                if alpha and is_grayish and touches_transparency(pixels, x, y, width, height):
                    to_clear.append((x, y))
        if not to_clear:
            break
        for x, y in to_clear:
            pixels[x, y] = (0, 0, 0, 0)
    return sprite


def remove_specks(sprite):
    """Removes small opaque blobs that are not part of the figure."""
    pixels = sprite.load()
    width, height = sprite.size
    label = [[-1] * height for _ in range(width)]
    components = []
    for start_x in range(width):
        for start_y in range(height):
            if label[start_x][start_y] != -1 or pixels[start_x, start_y][3] == 0:
                continue
            members, queue = [], deque([(start_x, start_y)])
            label[start_x][start_y] = len(components)
            while queue:
                x, y = queue.popleft()
                members.append((x, y))
                for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                    if 0 <= nx < width and 0 <= ny < height and label[nx][ny] == -1 and pixels[nx, ny][3] != 0:
                        label[nx][ny] = len(components)
                        queue.append((nx, ny))
            components.append(members)
    largest = max(len(members) for members in components)
    for members in components:
        if len(members) < largest * MIN_ISLAND_SHARE:
            for x, y in members:
                pixels[x, y] = (0, 0, 0, 0)
    return sprite.crop(sprite.getbbox())


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("sheet")
    parser.add_argument("out_dir")
    parser.add_argument("--background", choices=["light", "dark"], default="light")
    parser.add_argument("--order", default=DEFAULT_ORDER)
    arguments = parser.parse_args()

    names = arguments.order.split(",")
    is_background = make_background_test(arguments.background)
    sheet = Image.open(arguments.sheet).convert("RGB")
    out_dir = Path(arguments.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    width, height = sheet.size
    pixels = sheet.load()

    row_flags_all = [any(not is_background(pixels[x, y]) for x in range(0, width, 2)) for y in range(height)]
    bands = find_runs(row_flags_all, MIN_GAP)
    if len(bands) != len(COLORS):
        raise SystemExit(f"found {len(bands)} rows of figures instead of {len(COLORS)}: {bands}")
    for row_index, (top, bottom) in enumerate((top, bottom + 1) for top, bottom in bands):
        column_flags = [
            any(not is_background(pixels[x, y]) for y in range(top, bottom, 2)) for x in range(width)]
        columns = find_runs(column_flags, MIN_GAP)
        if len(columns) != len(names):
            raise SystemExit(f"row {row_index}: found {len(columns)} figures instead of {len(names)}: {columns}")

        for name, (left, right) in zip(names, columns):
            row_flags = [
                any(not is_background(pixels[x, y]) for x in range(left, right + 1)) for y in range(top, bottom)]
            rows = [index for index, flag in enumerate(row_flags) if flag]
            box = (max(left - PADDING, 0), max(top + rows[0] - PADDING, 0),
                   min(right + PADDING + 1, width), min(top + rows[-1] + PADDING + 1, height))
            sprite = remove_background(sheet.crop(box), is_background)
            if arguments.background == "light" and COLORS[row_index] == "black":
                sprite = remove_enclosed_background(sprite, is_background)
            if arguments.background == "light":
                sprite = remove_light_fringe(sprite)
            sprite = remove_specks(sprite)
            path = out_dir / f"{COLORS[row_index]}_{name}.png"
            sprite.save(path)
            print(path.name, sprite.size)


if __name__ == "__main__":
    main()
