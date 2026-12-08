"""Generates the sample textures in data/ (needs Pillow).

    python tools/make_textures.py data

road.png    - asphalt with white edge lines and a dashed yellow centre line.
              Image x runs across the strip (u), image y along it (v).
uv_grid.jpg - coloured checker grid, handy for seeing that the texture is not
              stretched along the curve. Saved as JPEG to show JPEG input.
"""
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

SIZE = 512


def make_road(path: Path) -> None:
    rng = random.Random(7)
    img = Image.new("RGB", (SIZE, SIZE))
    px = img.load()
    for y in range(SIZE):
        for x in range(SIZE):
            g = 96 + rng.randint(-16, 16)
            px[x, y] = (g, g, g + 3)
    img = img.filter(ImageFilter.GaussianBlur(0.6))

    d = ImageDraw.Draw(img)
    edge = int(SIZE * 0.05)
    line = int(SIZE * 0.035)
    # solid white edge lines
    d.rectangle([edge, 0, edge + line, SIZE], fill=(232, 232, 225))
    d.rectangle([SIZE - edge - line, 0, SIZE - edge, SIZE], fill=(232, 232, 225))
    # dashed yellow centre line: dash covers half of the tile height
    cx = SIZE // 2
    d.rectangle([cx - line // 2, SIZE // 4, cx + line // 2, SIZE * 3 // 4], fill=(240, 190, 40))
    img.save(path)


def make_uv_grid(path: Path) -> None:
    cells = 8
    step = SIZE // cells
    img = Image.new("RGB", (SIZE, SIZE))
    d = ImageDraw.Draw(img)
    for j in range(cells):
        for i in range(cells):
            r = int(60 + 180 * i / (cells - 1))
            b = int(60 + 180 * j / (cells - 1))
            shade = 1.0 if (i + j) % 2 == 0 else 0.6
            d.rectangle([i * step, j * step, (i + 1) * step - 1, (j + 1) * step - 1],
                        fill=(int(r * shade), int(110 * shade), int(b * shade)))
    d.line([0, 0, SIZE, 0], fill=(255, 255, 255), width=6)  # marks the start of each tile
    img.save(path, quality=92)


if __name__ == "__main__":
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "data")
    out.mkdir(parents=True, exist_ok=True)
    make_road(out / "road.png")
    make_uv_grid(out / "uv_grid.jpg")
    print("wrote", out / "road.png", "and", out / "uv_grid.jpg")
