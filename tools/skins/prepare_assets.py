"""Turns the full-size sprites into the images the game loads.

Usage: python -I prepare_assets.py <sprites_dir> <out_dir> [--replace-outline]

--replace-outline: for a sheet whose figures have a ragged dark glow instead of a clean outline
(the first, black-background sheet). The current sheet has clean outlines, so it is not needed.

All sprites get the same scale, so the pieces keep their relative heights (a pawn stays smaller
than a king). The result is about twice the size a piece has on the 800 px board, so it still
looks sharp in fullscreen, and the game only has to halve it.

- The hard 0/255 edge left by cutting the sheet is softened, so the outline is not jagged.
- Resizing uses Lanczos on premultiplied alpha, so no dark halo appears around the figures.
"""
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageFilter

TALLEST_TARGET_HEIGHT = 190   # px; the tallest piece fills about 94 px of a 100 px square, times two
EDGE_SOFTNESS = 1.2           # blur radius for the alpha edge, in source pixels
HALO_DARKNESS = 42            # pixels darker than this on the figure's border belong to the glow
HALO_PASSES = 8
OUTLINE_WIDTH = 4             # source pixels; about 2 px on the board
OUTLINE_COLOR = (16, 16, 18)
PADDING = OUTLINE_WIDTH + 2


def strip_dark_halo(sprite):
    """The sheet draws a ragged near-black glow around every figure. Peels it off from the
    outside in: a dark pixel touching transparency becomes transparent, a few times over."""
    result = sprite.copy()
    pixels = result.load()
    width, height = result.size
    for _ in range(HALO_PASSES):
        to_clear = []
        for x in range(width):
            for y in range(height):
                red, green, blue, alpha = pixels[x, y]
                if alpha == 0 or max(red, green, blue) > HALO_DARKNESS:
                    continue
                neighbours = ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1))
                if any(not (0 <= nx < width and 0 <= ny < height) or pixels[nx, ny][3] == 0 for nx, ny in neighbours):
                    to_clear.append((x, y))
        if not to_clear:
            break
        for x, y in to_clear:
            pixels[x, y] = (0, 0, 0, 0)
    return result


def add_outline(sprite):
    """A clean outline of the same width all around, like the knight has."""
    grown = sprite.getchannel("A").filter(ImageFilter.MaxFilter(2 * OUTLINE_WIDTH + 1))
    outlined = Image.new("RGBA", sprite.size, (*OUTLINE_COLOR, 0))
    outlined.putalpha(grown)
    outlined.alpha_composite(sprite)
    return outlined


def soften_edges(sprite):
    """Fades the outermost pixels of the figure. Only pixels that were already part of the figure
    change (min of the mask and a blurred mask), so no new pixels appear around it."""
    alpha = sprite.getchannel("A")
    blurred = alpha.filter(ImageFilter.GaussianBlur(EDGE_SOFTNESS))
    result = sprite.copy()
    result.putalpha(ImageChops.darker(alpha, blurred))
    return result


def resize(sprite, scale):
    size = (max(1, round(sprite.width * scale)), max(1, round(sprite.height * scale)))
    # "RGBa" is premultiplied alpha: transparent pixels do not bleed their color into the edge.
    return sprite.convert("RGBa").resize(size, Image.LANCZOS).convert("RGBA")


def main():
    arguments = [argument for argument in sys.argv[1:] if not argument.startswith("--")]
    replace_outline = "--replace-outline" in sys.argv[1:]
    sprites_dir, out_dir = Path(arguments[0]), Path(arguments[1])
    out_dir.mkdir(parents=True, exist_ok=True)
    sprites = {path.name: Image.open(path).convert("RGBA") for path in sorted(sprites_dir.glob("*.png"))}
    scale = TALLEST_TARGET_HEIGHT / max(sprite.height for sprite in sprites.values())

    for name, sprite in sprites.items():
        # A knight from draw_knight.py has a clean outline already.
        if replace_outline and "knight" not in name:
            padded = Image.new("RGBA", (sprite.width + 2 * PADDING, sprite.height + 2 * PADDING), (0, 0, 0, 0))
            padded.alpha_composite(sprite, (PADDING, PADDING))
            sprite = add_outline(strip_dark_halo(padded))
            sprite = sprite.crop(sprite.getbbox())
        result = resize(soften_edges(sprite), scale)
        result.save(out_dir / name, optimize=True)
        print(name, sprite.size, "->", result.size)


if __name__ == "__main__":
    main()
