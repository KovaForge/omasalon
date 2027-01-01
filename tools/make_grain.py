#!/usr/bin/env python3
"""Makes the grain pictures of the room from the surfaces in assets/real: grey, around one level, so that they only
add grain to the colours painted into the models. Run by hand from the repository; needs Pillow."""
from pathlib import Path

from PIL import Image, ImageFilter, ImageStat

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "data/models/salon"
LEVEL = 0.9  # what "no grain" is, as a share of white


def grain(grey, strength, name, size):
    stat = ImageStat.Stat(grey)
    mean, spread = stat.mean[0], stat.stddev[0] or 1.0
    table = [round(255 * min(1.0, max(0.0, LEVEL + strength * (v - mean) / spread))) for v in range(256)]
    # Three channels: Qt takes a picture of one channel for a red one.
    grey.point(table).resize(size, Image.LANCZOS).convert("RGB").save(OUT / name, quality=88)


def load(name):
    return Image.open(ROOT / "assets/real" / name).convert("RGB")


# The floor picture is turned so that its boards run away from the viewer, as the floor's planks do.
grain(load("floor.webp").convert("L").transpose(Image.ROTATE_90), 0.045, "grain-floor.jpg", (1024, 1024))
# The wall has no colour picture, only a relief: light it from the upper left.
r, g, _ = load("plaster-bump.webp").split()
relief = Image.blend(r.point(lambda v: 255 - v), g, 0.5).filter(ImageFilter.GaussianBlur(1.2))
grain(relief, 0.006, "grain-plaster.jpg", (512, 512))
# Linen for the clothes, very light.
grain(load("linen.webp").convert("L"), 0.03, "grain-linen.jpg", (512, 512))
# Oak with its grain from side to side.
grain(load("oak.webp").convert("L").transpose(Image.ROTATE_90), 0.05, "grain-oak.jpg", (512, 512))
