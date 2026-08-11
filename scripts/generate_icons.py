#!/usr/bin/env python3
"""Rasteriza resources/icons/app-icon.svg a PNG/ICO. Se corre en CI antes de cmake
porque AUTORCC necesita que app-icon.png ya exista en disco al momento del build."""
import io
import os

import cairosvg
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SVG_PATH = os.path.join(ROOT, "resources", "icons", "app-icon.svg")
PNG_PATH = os.path.join(ROOT, "resources", "icons", "app-icon.png")
ICO_PATH = os.path.join(ROOT, "packaging", "windows", "app.ico")

BG_COLOR = (91, 62, 219, 255)  # accent morado
SIZE = 512
PADDING = 96


def build_icon():
    glyph_png = cairosvg.svg2png(url=SVG_PATH, output_width=SIZE - PADDING * 2,
                                  output_height=SIZE - PADDING * 2)
    glyph = Image.open(io.BytesIO(glyph_png)).convert("RGBA")

    # el glyph de reicon es negro -> lo pintamos blanco para que resalte sobre el fondo
    r, g, b, a = glyph.split()
    white = Image.new("RGBA", glyph.size, (255, 255, 255, 255))
    white.putalpha(a)
    glyph = white

    canvas = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    mask = Image.new("L", (SIZE, SIZE), 0)
    draw = ImageDraw.Draw(mask)
    radius = SIZE // 5
    draw.rounded_rectangle([0, 0, SIZE, SIZE], radius=radius, fill=255)

    bg = Image.new("RGBA", (SIZE, SIZE), BG_COLOR)
    canvas.paste(bg, (0, 0), mask)
    canvas.alpha_composite(glyph, (PADDING, PADDING))
    return canvas


def main():
    os.makedirs(os.path.dirname(PNG_PATH), exist_ok=True)
    os.makedirs(os.path.dirname(ICO_PATH), exist_ok=True)

    icon = build_icon()
    icon.resize((256, 256), Image.LANCZOS).save(PNG_PATH)

    sizes = [(16, 16), (32, 32), (48, 48), (128, 128), (256, 256)]
    icon.save(ICO_PATH, sizes=sizes)
    print(f"OK -> {PNG_PATH}")
    print(f"OK -> {ICO_PATH}")


if __name__ == "__main__":
    main()
