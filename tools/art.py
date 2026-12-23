"""Tinez artwork that is not part of the rendered panel, drawn from code (Pillow + NumPy).

What shows behind PIANO's two panes of glass: the bar (tools/chassis/bar.png, rendered once by tools/render_bar.py)
and the pad, a field of small waves. Each little wave is one cycle worked out from the engine's own two pickup laws at
that place of the pad (left to right Morph, up Bark), so the picture is the sound: soft and round low down, bitten
higher up, brass on the tine's side and red on the reed's. Then the pad's puck and the Sounds mode tile's background.
The panel itself is tools/panel_paint.py + tools/render_plates.py.
"""
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

import panel
import panel_geom as G

HERE = Path(__file__).resolve().parent


@lru_cache(None)
def font(size, kind="semi"):
    name = {"semi": "BarlowSemiCondensed-SemiBold.ttf", "medium": "BarlowSemiCondensed-Medium.ttf",
            "black": "TitilliumWeb-Black.ttf", "bold": "TitilliumWeb-Bold.ttf"}[kind]
    return ImageFont.truetype(str(HERE / "fonts" / name), size)


def mix(a, b, t):
    return tuple(int(round(x + (y - x) * t)) for x, y in zip(a, b))


def bar_strip():
    im = Image.open(HERE / "chassis/bar.png").convert("RGBA")
    assert im.size == (G.BAR_W, G.BAR_H * panel.MORPHS * panel.SWINGS)
    return im


def wave(morph, bark, n=160):
    """one cycle of a firmly played middle note, morph and bark 0..1: the bar's sine through both pickup laws"""
    t = np.linspace(0, 1, n, endpoint=False)
    swing = 0.35 + 1.25 * bark
    x, v = swing * np.sin(2 * np.pi * t), swing * np.cos(2 * np.pi * t)
    u = x + 0.42
    tine = 2 * u / (1 + u * u) ** 2 * v
    u = x - 0.70
    reed = v / (1 + u * u) ** 2
    f = np.fft.rfft(reed - reed.mean())                       # the reed pickup's own high-pass
    h = np.arange(len(f)) * 262.0
    reed = np.fft.irfft(f * (1j * h / (880.0 + 1j * h)), n)
    tine = tine / np.abs(tine).max()
    reed = reed / np.abs(reed).max()
    y = np.cos(morph * np.pi / 2) * tine + np.sin(morph * np.pi / 2) * reed
    y = y - y.mean()
    return y / np.abs(y).max() * (0.42 + 0.58 * bark)


COLS, ROWS = 7, 5


def pad_bed():
    w, h, s = G.PAD_W, G.PAD_H, 3
    im = Image.new("RGBA", (w * s, h * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    ix, iy = G.PAD_IN
    cw, ch = (w - 2.0 * ix) / (COLS - 1), (h - 2.0 * iy) / (ROWS - 1)      # the first and last wave sit on the pad's edges
    for c in range(COLS):
        for r in range(ROWS):
            m, b = c / (COLS - 1.0), 1 - r / (ROWS - 1.0)
            colour = mix(G.BRASS, G.TOMATO, m)
            x0, yc = ix + (c - .5) * cw + 7, iy + r * ch
            y = wave(m, b)
            y = np.concatenate([y, y[:1]])
            pts = [((x0 + i / (len(y) - 1.0) * (cw - 14)) * s, (yc - q * (ch / 2 - 8)) * s) for i, q in enumerate(y)]
            d.line([(x0 * s, yc * s), ((x0 + cw - 14) * s, yc * s)], fill=colour + (46,), width=s)
            d.line(pts, fill=colour + (int(120 + 90 * b),), width=int(1.8 * s), joint="curve")
    glow = im.filter(ImageFilter.GaussianBlur(3.2 * s))
    glow.alpha_composite(im)
    return glow.resize((w, h), Image.LANCZOS)


def puck():
    """where the player put the piano: a pale ring with a dot, about 38 px"""
    z, s = 46, 6
    im = Image.new("RGBA", (z * s, z * s))
    c = z * s / 2.0

    def ring(d, col, wd):
        d.ellipse([c - 18 * s, c - 18 * s, c + 18 * s, c + 18 * s], outline=col, width=int(wd * s))
        d.ellipse([c - 4 * s, c - 4 * s, c + 4 * s, c + 4 * s], fill=col)

    d = ImageDraw.Draw(im)
    d.ellipse([c - 19 * s, c - 19 * s, c + 19 * s, c + 19 * s], fill=(8, 12, 10, 150))
    ring(d, (4, 8, 6, 220), 5.5)
    im = im.filter(ImageFilter.GaussianBlur(1.0 * s))
    ring(ImageDraw.Draw(im), G.WARM + (255,), 2.6)
    return im.resize((z, z), Image.LANCZOS)


def tile_art(w=1080, h=440):
    """Background for the Sounds mode tile: the lid's powder blue, with the field of waves running across it, brass to red."""
    s = 2
    yy, xx = np.mgrid[0:h * s, 0:w * s] / float(s)
    base = np.array((104, 158, 182), np.float32) * (1.18 - 0.5 * (((xx - w / 2) / w) ** 2 + ((yy - h / 2) / h) ** 2))[..., None]
    im = Image.fromarray(np.clip(base, 0, 255).astype("u1")).convert("RGBA")
    lines = Image.new("RGBA", im.size)
    d = ImageDraw.Draw(lines)
    rows = 9
    for r in range(rows):
        far = abs(r - (rows - 1) / 2.0) / ((rows - 1) / 2.0)
        yc = 26 + r * (h - 52) / (rows - 1.0)
        ys = np.concatenate([wave(c / 8.0, .25 + .75 * far) for c in range(9)])
        n = len(ys)
        k = np.hanning(9)
        ys = np.convolve(ys, k / k.sum(), "same")
        for i in range(0, n - 1):
            m = i / float(n)
            p = [(i / (n - 1.0) * w * s, (yc - ys[i] * 24) * s), ((i + 1) / (n - 1.0) * w * s, (yc - ys[i + 1] * 24) * s)]
            d.line(p, fill=mix((250, 214, 140), (214, 62, 40), m) + (int(110 + 140 * far),), width=int(3 * s))
    im.alpha_composite(lines.filter(ImageFilter.GaussianBlur(5 * s)))
    im.alpha_composite(lines)
    return im.resize((w, h), Image.LANCZOS).convert("RGB")
