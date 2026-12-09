"""Draw the clock face's small temperature marks as white PNGs.

The house marks the indoor temperature and the pine tree the outdoor one. They
are white on transparent so LVGL can tint them to the theme with image_recolor.
Lines are drawn 8x larger and scaled down, which keeps 1 px strokes smooth.

Usage (from the repo root):
    python tools/marks/make_marks.py

Writes lvgl_ui_project/images/mark_house_11.png and mark_pine_12.png. Change
SIZES and the file names in globals.xml together.
"""
from pathlib import Path
from PIL import Image, ImageDraw

SUPERSAMPLE = 8
STROKE = 1.15          # line width in final pixels
WHITE = (255, 255, 255, 255)
OUT_DIR = Path(__file__).resolve().parents[2] / "lvgl_ui_project" / "images"
SIZES = {"house": 11, "pine": 12}


def draw(kind: str, size: int) -> Image.Image:
    n = size * SUPERSAMPLE
    im = Image.new("RGBA", (n, n))
    d = ImageDraw.Draw(im)
    w = round(STROKE * SUPERSAMPLE)

    def p(x: float, y: float) -> tuple[float, float]:
        return (x * (n - 1), y * (n - 1))

    if kind == "house":
        d.line([p(0.02, 0.5), p(0.5, 0.06), p(0.98, 0.5)], fill=WHITE, width=w, joint="curve")
        d.line([p(0.17, 0.38), p(0.17, 0.96), p(0.83, 0.96), p(0.83, 0.38)], fill=WHITE, width=w, joint="curve")
        d.line([p(0.42, 0.96), p(0.42, 0.7), p(0.58, 0.7), p(0.58, 0.96)], fill=WHITE, width=w, joint="curve")
    elif kind == "pine":
        d.line([p(0.5, 0.02), p(0.18, 0.42), p(0.34, 0.42), p(0.08, 0.78), p(0.92, 0.78),
                p(0.66, 0.42), p(0.82, 0.42), p(0.5, 0.02)], fill=WHITE, width=w, joint="curve")
        d.line([p(0.5, 0.78), p(0.5, 0.98)], fill=WHITE, width=w)
    else:
        raise ValueError(kind)

    return im.resize((size, size), Image.LANCZOS)


def main() -> None:
    for kind, size in SIZES.items():
        path = OUT_DIR / f"mark_{kind}_{size}.png"
        draw(kind, size).save(path)
        print(path)


if __name__ == "__main__":
    main()
