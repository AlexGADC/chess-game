"""Cuts the 6x2 piece sheet into 12 transparent PNG sprites.

Usage: python -I slice_sheet.py <sheet> <out_dir>
Row 1 = white, row 2 = black; columns = king, queen, rook, bishop, knight, pawn.
"""
import sys
from collections import deque
from pathlib import Path

from PIL import Image

BACKGROUND_THRESHOLD = 6    # a pixel darker than this (all channels) counts as background
MIN_GAP = 12                # empty columns needed between two figures
PADDING = 6
MIN_ISLAND_SHARE = 0.01  # opaque blobs smaller than this share of the figure are specks
NAMES = ["king", "queen", "rook", "bishop", "knight", "pawn"]
COLORS = ["white", "black"]


def is_background(pixel):
    return max(pixel[:3]) <= BACKGROUND_THRESHOLD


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


def remove_background(sprite):
    """Makes transparent only the dark pixels connected to the border, so dark parts inside a
    figure (outlines, black pieces) stay opaque."""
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


def remove_specks(sprite):
    """Removes small opaque blobs that are not part of the figure (leftovers of the sheet's glow)."""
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
    sheet = Image.open(sys.argv[1]).convert("RGB")
    out_dir = Path(sys.argv[2])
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
        if len(columns) != len(NAMES):
            raise SystemExit(f"row {row_index}: found {len(columns)} figures instead of {len(NAMES)}: {columns}")

        for name, (left, right) in zip(NAMES, columns):
            row_flags = [
                any(not is_background(pixels[x, y]) for x in range(left, right + 1)) for y in range(top, bottom)]
            rows = [index for index, flag in enumerate(row_flags) if flag]
            box = (max(left - PADDING, 0), max(top + rows[0] - PADDING, 0),
                   min(right + PADDING + 1, width), min(top + rows[-1] + PADDING + 1, height))
            sprite = remove_specks(remove_background(sheet.crop(box)))
            path = out_dir / f"{COLORS[row_index]}_{name}.png"
            sprite.save(path)
            print(path.name, sprite.size)


if __name__ == "__main__":
    main()
