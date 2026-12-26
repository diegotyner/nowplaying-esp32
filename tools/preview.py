"""Compares every algorithm on every image in samples/ and covers/."""
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageOps
from dither_lib import ALGOS, run

HERE = Path(__file__).parent
SIZE, SCALE, GAP, HEADER = 64, 4, 8, 20
CELL = SIZE * SCALE


def load(path):
    img = ImageOps.exif_transpose(Image.open(path)).convert("RGB")
    return np.array(ImageOps.fit(img, (SIZE, SIZE)))


def to_gray(rgb):  # same formula as cover_art.cpp
    r, g, b = (rgb[..., i].astype(int) for i in range(3))
    return ((r * 77 + g * 150 + b * 29) >> 8).astype(np.uint8)


ramp = np.tile(np.linspace(0, 255, SIZE).astype(np.uint8), (SIZE, 1))
images = [np.stack([ramp] * 3, axis=-1)]  # gradient, always included
for folder in ("samples", "covers"):
    for path in sorted((HERE / folder).glob("*")):
        if path.suffix.lower() in {".png", ".jpg", ".jpeg", ".webp"}:
            images.append(load(path))

columns = ["original", "gray"] + ALGOS
sheet = Image.new("RGB", (len(columns) * (CELL + GAP), HEADER + len(images) * (CELL + GAP)), "#333")
draw = ImageDraw.Draw(sheet)
for col, name in enumerate(columns):
    draw.text((col * (CELL + GAP) + 4, 4), name, fill="white")

for row, rgb in enumerate(images):
    gray = to_gray(rgb)
    cells = [rgb, gray] + [run(name, gray) * 255 for name in ALGOS]
    for col, cell in enumerate(cells):
        big = Image.fromarray(cell).resize((CELL, CELL), Image.Resampling.NEAREST)
        sheet.paste(big, (col * (CELL + GAP), HEADER + row * (CELL + GAP)))

out = HERE / "output" / "comparison.png"
out.parent.mkdir(exist_ok=True)
sheet.save(out)
print(f"Saved {out} ({len(images)} images)")
