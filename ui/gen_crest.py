#!/usr/bin/env python3
"""Draws the coat of arms: a red shield, a battle axe and a chain flail crossed over it, two horses and a motto ribbon.
Writes assets/crest.svg; gen_art.py renders it. All shapes are made here, so they are easy to change."""
import math, pathlib
R = pathlib.Path(__file__).resolve().parent.parent
O = []                                                        # svg fragments, back to front
def add(s): O.append(s)
def path(p, close=True): return "M" + " L".join(f"{x:.1f},{y:.1f}" for x, y in p) + ("Z" if close else "")
INK = "#0b0203"

# ---- supporters: a rearing horse, mirrored. assets/horse.png is recoloured from the public-domain coat of arms of Pennsylvania.
import base64
HX, HY, HS = -322, 200, 644                                   # left, top and size of the left horse
png = base64.b64encode((R / "assets/horse.png").read_bytes()).decode()
def horses():
    for f in ("", 'transform="translate(1000,0) scale(-1,1)"'): add(f'<g {f}><image x="{HX}" y="{HY}" width="{HS}" height="{HS*1171/1162:.0f}" href="data:image/png;base64,{png}"/></g>')

# ---- shield
S = "M262,218 C330,262 420,250 500,196 C580,250 670,262 738,218 C756,470 730,668 500,812 C270,668 244,470 262,218Z"
horses()
add(f'<path d="{S}" transform="translate(6,14)" fill="#000" opacity=".55" filter="url(#soft)"/>')
add(f'<path d="{S}" fill="url(#rim)" stroke="{INK}" stroke-width="8"/>')
add(f'<g clip-path="url(#in)"><rect x="200" y="150" width="600" height="700" fill="url(#field)"/>')
for r in range(12):                                          # diapering: rows of small lilies in a darker red
    for c in range(9):
        x, y = 260 + c * 60 + (r % 2) * 30, 230 + r * 52
        add(f'<path transform="translate({x},{y}) scale(.62)" d="M0,-24 C9,-12 9,0 3,9 L10,9 C12,0 22,-4 24,6 C25,14 16,16 14,11 L4,14 L4,24 L-4,24 L-4,14 L-14,11 C-16,16 -25,14 -24,6 C-22,-4 -12,0 -10,9 L-3,9 C-9,0 -9,-12 0,-24Z" fill="#5c0508" opacity=".62"/>')
add('<rect x="500" y="150" width="300" height="700" fill="#2a0003" opacity=".30"/><ellipse cx="400" cy="300" rx="210" ry="150" fill="#ff5a45" opacity=".20" filter="url(#soft2)"/></g>')
add(f'<path d="{S}" transform="translate(500,500) scale(.915) translate(-500,-497)" fill="none" stroke="{INK}" stroke-width="6"/>')
add(f'<path d="{S}" transform="translate(500,500) scale(.955) translate(-500,-497)" fill="none" stroke="#ff8d74" stroke-opacity=".55" stroke-width="2.5"/>')

# ---- weapons, drawn upright and then crossed
add('<g transform="translate(500,520) scale(.88) translate(-500,-520)">')
def shaft(y0, y1, w):
    s = f'<rect x="{-w/2}" y="{y0}" width="{w}" height="{y1-y0}" rx="6" fill="url(#wood)" stroke="{INK}" stroke-width="5"/>'
    for k in range(7): yy = y1 - 150 + k * 17; s += f'<path d="M{-w/2-1},{yy} L{w/2+1},{yy-11}" stroke="#8c1015" stroke-width="8"/><path d="M{-w/2-1},{yy+5} L{w/2+1},{yy-6}" stroke="{INK}" stroke-width="2"/>'   # leather grip
    return s + f'<circle cx="0" cy="{y1+8}" r="{w*.72}" fill="url(#steel)" stroke="{INK}" stroke-width="5"/>'
add('<g filter="url(#drop)"><g transform="translate(500,520) rotate(-41)">')          # flail handle, leaning left
add(shaft(-330, 400, 25)); add(f'<rect x="-19" y="-372" width="38" height="66" rx="7" fill="url(#steel)" stroke="{INK}" stroke-width="5"/><path d="M-19,-352H19M-19,-326H19" stroke="{INK}" stroke-width="3"/><circle cx="0" cy="-384" r="15" fill="none" stroke="{INK}" stroke-width="17"/><circle cx="0" cy="-384" r="15" fill="none" stroke="#cfcfcf" stroke-width="8"/>')
add('</g></g>')
a = math.radians(-41); x0, y0 = 500 + 392 * math.sin(a), 520 - 392 * math.cos(a)        # chain from the eye, over and down to the ball
P0, P1, P2, P3 = (x0, y0), (x0 - 72, y0 - 62), (x0 - 136, y0 + 10), (118, 402)
bz = lambda t: tuple((1-t)**3*p+3*(1-t)**2*t*q+3*(1-t)*t*t*r+t**3*s for p, q, r, s in zip(P0, P1, P2, P3))
add('<g filter="url(#drop)">'); fine = [bz(k / 600) for k in range(601)]; acc, marks, want = 0, [], 8.0
for p, q in zip(fine, fine[1:]):
    acc += math.dist(p, q)
    if acc >= want: marks.append((*q, math.degrees(math.atan2(q[1]-p[1], q[0]-p[0])))); want += 25
for k, (x, y, d) in enumerate(marks):
    ry = 11 if k % 2 == 0 else 4
    add(f'<g transform="translate({x:.1f},{y:.1f}) rotate({d:.1f})"><ellipse rx="19" ry="{ry}" fill="none" stroke="{INK}" stroke-width="13"/><ellipse rx="19" ry="{ry}" fill="none" stroke="url(#link)" stroke-width="6.5"/></g>')
bx, by, r = 112, 474, 62
for k in range(12):
    t = math.radians(k * 30 + 15); tip = (bx + math.cos(t) * r * 1.62, by + math.sin(t) * r * 1.62); w = .20
    b1, b2 = [(bx + math.cos(t + s) * r * .95, by + math.sin(t + s) * r * .95) for s in (-w, w)]; mid = (bx + math.cos(t) * r * .9, by + math.sin(t) * r * .9)
    add(f'<path d="{path([b1, tip, b2])}" fill="#dcdcdc" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/><path d="{path([mid, tip, b2])}" fill="#6d6d70"/>')
add(f'<circle cx="{bx}" cy="{by}" r="{r}" fill="url(#ball)" stroke="{INK}" stroke-width="6"/>')
for x, y, q in ((-22, -20, 1), (20, -24, .9), (30, 14, .85), (-6, 8, 1.1), (-34, 20, .85), (10, 38, .85)):
    add(f'<path transform="translate({bx+x},{by+y}) scale({q})" d="M0,-13 L12,8 L-12,8Z" fill="#ededed" stroke="{INK}" stroke-width="3.5" stroke-linejoin="round"/><path transform="translate({bx+x},{by+y}) scale({q})" d="M0,-13 L12,8 L1,8Z" fill="#77777b"/>')
add('</g>')
add('<g filter="url(#drop)"><g transform="translate(500,520) rotate(41)">')           # axe, leaning right
add(shaft(-430, 400, 27))
BL = "M12,-372 C52,-376 84,-398 104,-446 C176,-372 178,-216 112,-138 C92,-196 58,-230 12,-240Z"
add(f'<path d="M-12,-350 C-44,-352 -64,-340 -118,-352 C-84,-318 -74,-296 -86,-262 C-58,-280 -40,-262 -12,-264Z" fill="url(#steel)" stroke="{INK}" stroke-width="6" stroke-linejoin="round"/>')   # rear fluke
add(f'<path d="{BL}" fill="url(#blade)" stroke="{INK}" stroke-width="6" stroke-linejoin="round"/><path d="M104,-440 C168,-368 170,-222 113,-146 C138,-226 138,-360 104,-440Z" fill="#fbfbfb" stroke="{INK}" stroke-opacity=".45" stroke-width="2"/>')
add(f'<path d="M34,-338 C60,-344 84,-356 98,-380 M34,-274 C62,-266 84,-250 98,-224" fill="none" stroke="{INK}" stroke-width="4" stroke-linecap="round" opacity=".7"/><circle cx="74" cy="-306" r="15" fill="#8c1015" stroke="{INK}" stroke-width="5"/>')
add(f'<rect x="-22" y="-388" width="44" height="164" rx="7" fill="url(#steel)" stroke="{INK}" stroke-width="6"/><path d="M-22,-362H22M-22,-250H22" stroke="{INK}" stroke-width="3.5"/><circle cx="0" cy="-332" r="6" fill="{INK}"/><circle cx="0" cy="-280" r="6" fill="{INK}"/>')
add(f'<path d="M-15,-388 L0,-476 L15,-388Z" fill="#e4e4e4" stroke="{INK}" stroke-width="5.5" stroke-linejoin="round"/><path d="M0,-388 L0,-470 L13,-390Z" fill="#7b7b7f"/>')
add('</g></g>')

add('</g>')
# ---- ribbon and motto
for f in ("", 'transform="translate(1000,0) scale(-1,1)"'):
    add(f'<g {f}><path d="M262,842 C150,806 20,806 -110,846 L-60,884 L-124,934 C20,900 160,900 286,924Z" fill="#6d0a0d" stroke="{INK}" stroke-width="6" stroke-linejoin="round"/><path d="M262,842 L286,924 L318,890Z" fill="#2c0304" stroke="{INK}" stroke-width="5" stroke-linejoin="round"/></g>')
add(f'<path d="M252,824 C400,888 600,888 748,824 L738,904 C600,966 400,966 262,904Z" fill="url(#ribbon)" stroke="{INK}" stroke-width="6" stroke-linejoin="round"/><path d="M264,838 C400,898 600,898 736,838" fill="none" stroke="#ff9d86" stroke-opacity=".6" stroke-width="2.5"/>')
from fontTools.ttLib import TTFont                             # the motto is stored as outlines, so any SVG viewer shows it
from fontTools.pens.svgPathPen import SVGPathPen
T = TTFont(R / "assets/DistortionMasterFraktur.ttf"); G = T.getGlyphSet(); cm = T.getBestCmap(); word = "Fortissimo"; sc = .070; sp = 26
tot = sum(G[cm[ord(c)]].width + sp for c in word) - sp; x = -tot / 2
for c in word:
    g = G[cm[ord(c)]]; pen = SVGPathPen(G); g.draw(pen); X = 500 + (x + g.width / 2) * sc; u = (X - 500) / 248; y = 931 - 46 * u * u; tilt = -math.degrees(math.atan(2 * 46 * u / 248))
    add(f'<path transform="translate({X:.1f},{y:.1f}) rotate({tilt:.2f}) scale({sc},-{sc}) translate({-g.width/2},0)" d="{pen.getCommands()}" fill="#fff1df"/>'); x += g.width + sp

defs = f'''<defs><clipPath id="in"><path d="{S}" transform="translate(500,500) scale(.915) translate(-500,-497)"/></clipPath>
<linearGradient id="field" x1="0" y1="0" x2=".7" y2="1"><stop offset="0" stop-color="#d81f1f"/><stop offset=".5" stop-color="#ac1013"/><stop offset="1" stop-color="#5a0508"/></linearGradient>
<linearGradient id="rim" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#f0392f"/><stop offset=".5" stop-color="#8d0d10"/><stop offset="1" stop-color="#3d0305"/></linearGradient>
<linearGradient id="leaf" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#c3191a"/><stop offset="1" stop-color="#6d080b"/></linearGradient>
<linearGradient id="leafd" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#7c0c0f"/><stop offset="1" stop-color="#3a0406"/></linearGradient>
<linearGradient id="ribbon" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#8f0f12"/><stop offset=".5" stop-color="#c81d1d"/><stop offset="1" stop-color="#8f0f12"/></linearGradient>
<linearGradient id="wood" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#3a3335"/><stop offset=".35" stop-color="#6b6264"/><stop offset="1" stop-color="#1b1618"/></linearGradient>
<linearGradient id="steel" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#8b8b8f"/><stop offset=".35" stop-color="#f2f2f2"/><stop offset="1" stop-color="#6a6a6e"/></linearGradient>
<linearGradient id="link" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#f4f4f4"/><stop offset="1" stop-color="#8f8f93"/></linearGradient>
<linearGradient id="blade" x1="0" y1="0" x2="1" y2=".25"><stop offset="0" stop-color="#77777b"/><stop offset=".55" stop-color="#c9c9cc"/><stop offset="1" stop-color="#9a9a9e"/></linearGradient>
<radialGradient id="ball" cx=".36" cy=".32" r=".75"><stop offset="0" stop-color="#e9e9ea"/><stop offset=".5" stop-color="#8b8b90"/><stop offset="1" stop-color="#2c2c2f"/></radialGradient>
<filter id="soft" x="-20%" y="-20%" width="140%" height="140%"><feGaussianBlur stdDeviation="12"/></filter><filter id="soft2" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="50"/></filter>
<filter id="drop" x="-20%" y="-20%" width="140%" height="140%"><feDropShadow dx="5" dy="9" stdDeviation="6" flood-color="#000" flood-opacity=".6"/></filter></defs>'''
(R / "assets/crest.svg").write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="-335 112 1670 850" width="1670" height="850">{defs}{"".join(O)}</svg>\n')
