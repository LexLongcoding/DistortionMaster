#!/usr/bin/env python3
"""Draws the static artwork (panel, knob, footswitch), renders the coat of arms, and embeds it all with the font in ui/Assets.h.
Needs: numpy, pillow, fonttools and rsvg-convert (librsvg2-bin). Run from anywhere; edit the numbers here to restyle the pedal."""
import pathlib, subprocess, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R = pathlib.Path(__file__).resolve().parent.parent
W, H, S = 580, 840, 2                       # panel size in points, and pixels per point
TITLE = "Distortion Master"

def panel():
    """A plain black rectangle with square corners, a fine red rule and the name in blackletter."""
    h, w = H * S, W * S; rng = np.random.default_rng(3); yy, xx = np.mgrid[0:h, 0:w].astype(np.float32); u, v = xx / w, yy / h
    base = .050 - .018 * v + .022 * np.exp(-(((u - .5) / .6) ** 2 + ((v - .08) / .30) ** 2))
    grain = np.asarray(Image.fromarray(rng.integers(0, 255, (h, w), np.uint8)).filter(ImageFilter.GaussianBlur(1.1)), np.float32) / 255 - .5
    img = np.repeat((base + grain * .045)[..., None], 3, 2) * np.array([1, .975, .97], np.float32)
    img += np.array([.075, .004, .004], np.float32) * np.exp(-(((u - .5) / .46) ** 2 + ((v - .57) / .24) ** 2))[..., None]     # faint red glow behind the arms
    rule = Image.new("L", (w, h), 0); d = ImageDraw.Draw(rule); a, b, k = 13 * S, 18 * S, 13 * S
    d.rectangle([a, a, w - a, h - a], outline=255, width=3); d.rectangle([b, b, w - b, h - b], outline=120, width=1)
    for cx in (a, w - a):                                      # lozenges on the corners
        for cy in (a, h - a): d.polygon([(cx, cy - k), (cx + k, cy), (cx, cy + k), (cx - k, cy)], fill=0); q = k - 6; d.polygon([(cx, cy - q), (cx + q, cy), (cx, cy + q), (cx - q, cy)], fill=255)
    m = np.asarray(rule, np.float32)[..., None] / 255; img = img * (1 - m) + np.array([.56, .055, .06], np.float32) * m * (1 + grain[..., None] * .5)
    t = Image.new("L", (w, h), 0); size = 71 * S; f = ImageFont.truetype(str(R / "assets/DistortionMasterFraktur.ttf"), size); d = ImageDraw.Draw(t)
    while d.textlength(TITLE, font=f) > (W - 72) * S: size -= 1; f = ImageFont.truetype(str(R / "assets/DistortionMasterFraktur.ttf"), size)
    d.text((w / 2, 82 * S), TITLE, 255, font=f, anchor="ms"); m = np.asarray(t, np.float32) / 255; ramp = np.clip((yy - 36 * S) / (50 * S), 0, 1)[..., None]
    col = np.array([.95, .20, .16], np.float32) * (1 - ramp) + np.array([.60, .04, .05], np.float32) * ramp
    sh = np.zeros_like(m); sh[4:, 3:] = m[:-4, :-3]; lit = np.clip(m - np.roll(m, 2, 0), 0, 1)
    img *= 1 - .85 * sh[..., None]; img = img * (1 - m[..., None]) + col * m[..., None]; img += lit[..., None] * np.array([.35, .16, .13], np.float32)
    e = np.minimum.reduce([xx, yy, w - 1 - xx, h - 1 - yy]); img += (np.exp(-(e / (2.2 * S)) ** 2) * (.17 - .16 * v))[..., None]     # square edge, lit from above
    return Image.fromarray((np.clip(img, 0, 1) * 255 + .5).astype(np.uint8))

def disc(n):
    y, x = (np.mgrid[0:n, 0:n].astype(np.float32) - (n - 1) / 2) / (n / 2); return x, y, np.hypot(x, y), np.arctan2(y, x)
def brushed(a, r, rng, turns=150, lobes=((-2.2, .30, .42), (.95, .24, .34), (2.5, .10, .30), (-.55, .10, .28))):
    g = np.full_like(a, .60)                  # machined aluminium: bright fans of light plus fine concentric rings
    for c, amp, wd in lobes: q = np.angle(np.exp(1j * (a - c))); g += amp * np.exp(-(q / wd) ** 2)
    ring = rng.normal(0, 1, turns * 2).astype(np.float32); return g + .022 * ring[np.clip((r * turns).astype(int), 0, turns * 2 - 1)]
def cover(r, edge, n): return np.clip((edge - r) * n / 2, 0, 1)

def knob(n=360):
    """Silver knurled knob seen from above; the pointer is drawn live so the light stays put while it turns."""
    rng = np.random.default_rng(5); x, y, r, a = disc(n); out = np.zeros((n, n, 4), np.float32)
    def lay(v, m): v = np.clip(v, 0, 1)[..., None] * np.array([1, .995, .985], np.float32); out[..., :3] = out[..., :3] * (1 - m[..., None]) + v * m[..., None]; out[..., 3] = out[..., 3] + m * (1 - out[..., 3])
    lay(np.zeros_like(r), np.clip((.99 - np.hypot(x, y - .035)) / .10, 0, 1) * .60)                                       # shadow
    lay(brushed(a, r, rng) * .90 - .10 * np.clip((r - .84) / .07, 0, 1), cover(r, .91, n))                                 # flared skirt
    lay(np.full_like(r, .12), cover(np.hypot(x, y - .012), .745, n) * .75)
    k = 64; p = np.abs(((a / (2 * np.pi) * k + r * 17) % 1) - .5) * 2; q = np.abs(((a / (2 * np.pi) * k - r * 17) % 1) - .5) * 2   # crossed knurl
    light = .5 + .5 * np.cos(a + 2.2); lay(.10 + (.28 + .50 * light) * np.minimum(p, q) ** .7 * 1.35, cover(r + .012 * np.cos(a * k), .72, n))
    lay(np.full_like(r, .92) - .5 * (y / .6 + .5), cover(r, .575, n)); lay(brushed(a, r, rng, 220) + .04, cover(r, .545, n))  # polished chamfer, spun top
    return Image.fromarray((np.dstack([out[..., :3] / np.maximum(out[..., 3:], 1e-4), out[..., 3]]).clip(0, 1) * 255 + .5).astype(np.uint8), "RGBA")

def footswitch(n=240):
    rng = np.random.default_rng(6); x, y, r, a = disc(n); out = np.zeros((n, n, 4), np.float32)
    def lay(v, m): out[..., :3] = out[..., :3] * (1 - m[..., None]) + np.clip(v, 0, 1)[..., None] * m[..., None]; out[..., 3] = out[..., 3] + m * (1 - out[..., 3])
    lay(np.zeros_like(r), np.clip((.99 - np.hypot(x, y - .03)) / .10, 0, 1) * .6)
    hexr = r * np.cos((a + np.pi / 6) % (np.pi / 3) - np.pi / 6) / .87; lay(brushed(a, r, rng, 60) * .72, cover(hexr, .90, n)); lay(np.full_like(r, .10), cover(r, .66, n) * .8)
    lay(.52 - .42 * y - .1 * x, cover(r, .62, n)); lay(.80 - .30 * r - .38 * y + .35 * np.exp(-(((x + .16) / .2) ** 2 + ((y + .22) / .13) ** 2)), cover(r, .53, n))
    return Image.fromarray((np.dstack([out[..., :3] / np.maximum(out[..., 3:], 1e-4), out[..., 3]]).clip(0, 1) * 255 + .5).astype(np.uint8), "RGBA")

if __name__ == "__main__":
    subprocess.run([sys.executable, str(R / "ui/gen_crest.py")], check=True)
    subprocess.run(["rsvg-convert", "-w", "1100", str(R / "assets/crest.svg"), "-o", str(R / "assets/crest.png")], check=True)
    panel().save(R / "assets/panel.png"); knob().save(R / "assets/knob.png"); footswitch().save(R / "assets/footswitch.png")
    with open(R / "ui/Assets.h", "w") as f:
        f.write("// generated by ui/gen_art.py\n#pragma once\n")
        for n, p in (("kPanelPng", "panel.png"), ("kCrestPng", "crest.png"), ("kKnobPng", "knob.png"), ("kFootPng", "footswitch.png"), ("kFontTtf", "DistortionMasterFraktur.ttf")):
            b = (R / "assets" / p).read_bytes(); f.write(f"static const unsigned char {n}[]={{{','.join(map(str, b))}}};\n")
