"""Draws the knight sprite (a blocky horse bust facing left) in the style of the other pieces.

Usage: python -I draw_knight.py <out_dir>
Writes white_knight.png and black_knight.png.
"""
import random
import sys
from pathlib import Path

from PIL import Image, ImageFilter

CELL = 10            # screen pixels per grid cell
OUTLINE = 3          # dark outline around the figure, in screen pixels
NOISE = 9            # random brightness change per cell, like a block texture

# B body, H highlight (top / front faces), S shadow, N nostril, E eye, M mane,
# R bridle, G base top, g base bottom. '.' is transparent.
GRID = [
    "..........HH....HH......",
    "..........HB....HB......",
    "..........BB...HBBM.....",
    ".........HHHHHHHHMM.....",
    "........HBBBBBBBBMMM....",
    ".......HBBEEBBBBBMMM....",
    "......HBBBEEBBBBBBMMM...",
    ".....HBBBBBBBBBBBBMMM...",
    "....HBBRRRRRRRBBBBBMMM..",
    "...HBBRBBBBBBBRBBBBMMM..",
    "..HBBRBBBBBBBBBRBBBBMMM.",
    ".HBBBRBBBBBBBBBBRBBBMMM.",
    "HBBBRBBBBBBBBBBBBRBBBMMM",
    "SSSSRSS.BBBBBBBBBBRBBMMM",
    "SNSSRSS..BBBBBBBBBBBBMMM",
    "SSSSSSS..BBBBBBBBBBBBMMM",
    ".SSSSS...BBBBBBBBBBBBMMM",
    ".........BBBBBBBBBBBBBMM",
    "........HBBBBBBBBBBBBBMM",
    "........BBBBBBBBBBBBBBMM",
    ".......HBBBBBBBBBBBBBBBM",
    ".......BBBBBBBBBBBBBBBBS",
    "......HBBBBBBBBBBBBBBBBS",
    "......BBBBBBBBBBBBBBBBSS",
    ".....SBBBBBBBBBBBBBBBBSS",
    ".....SSSBBBBBBBBBBBBBSSS",
    "....GGGGGGGGGGGGGGGGGGGG",
    "....GGGGGGGGGGGGGGGGGGGG",
    "....gggggggggggggggggggg",
]

PALETTES = {
    "white": {
        "B": (222, 222, 222), "H": (244, 244, 244), "S": (172, 172, 178), "N": (95, 95, 100),
        "E": (28, 28, 30), "M": (188, 188, 194), "R": (122, 82, 46),
        "G": (232, 182, 44), "g": (176, 128, 30),
        "outline": (18, 18, 18),
    },
    "black": {
        "B": (62, 60, 70), "H": (86, 83, 96), "S": (42, 40, 50), "N": (24, 24, 28),
        "E": (176, 64, 232), "M": (36, 34, 44), "R": (102, 70, 44),
        "G": (132, 44, 204), "g": (86, 26, 140),
        "outline": (10, 10, 12),
    },
}


def vary(color, rng):
    delta = rng.randint(-NOISE, NOISE)
    return tuple(max(0, min(255, channel + delta)) for channel in color)


def draw(palette, seed):
    rng = random.Random(seed)
    columns = max(len(row) for row in GRID)
    margin = OUTLINE + 1
    image = Image.new("RGBA", (columns * CELL + 2 * margin, len(GRID) * CELL + 2 * margin), (0, 0, 0, 0))
    pixels = image.load()

    for row_index, row in enumerate(GRID):
        for col_index, symbol in enumerate(row.ljust(columns, ".")):
            if symbol == ".":
                continue
            # The eye keeps its exact color; everything else gets a little block-texture noise.
            color = palette[symbol] if symbol == "E" else vary(palette[symbol], rng)
            for dy in range(CELL):
                for dx in range(CELL):
                    pixels[margin + col_index * CELL + dx, margin + row_index * CELL + dy] = (*color, 255)

    # A thin dark outline around the whole figure, like the other sprites have.
    alpha = image.getchannel("A")
    grown = alpha.filter(ImageFilter.MaxFilter(2 * OUTLINE + 1))
    outlined = Image.new("RGBA", image.size, (*palette["outline"], 0))
    outlined.putalpha(grown)
    outlined.alpha_composite(image)
    return outlined


def main():
    out_dir = Path(sys.argv[1])
    out_dir.mkdir(parents=True, exist_ok=True)
    for index, (color_name, palette) in enumerate(PALETTES.items()):
        sprite = draw(palette, seed=index + 7)
        path = out_dir / f"{color_name}_knight.png"
        sprite.save(path)
        print(path.name, sprite.size)


if __name__ == "__main__":
    main()
