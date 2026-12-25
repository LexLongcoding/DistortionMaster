#!/usr/bin/env python3
"""Makes assets/DistortionMasterFraktur.ttf from Euler Fraktur Bold (AMS / Hermann Zapf, SIL OFL 1.1), which TeX ships as eufb10.pfb.
Its licence reserves the original name, so the converted font has its own. Usage: gen_font.py path/to/eufb10.pfb"""
import pathlib, sys
from fontTools.t1Lib import T1Font
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.transformPen import TransformPen
R = pathlib.Path(__file__).resolve().parent.parent
f = T1Font(sys.argv[1]); f.parse(); gs = f.getGlyphSet()
from fontTools.agl import toUnicode
glyphs, metrics, cmap = {}, {}, {}
for n in [".notdef"] + sorted(k for k in gs.keys() if k != ".notdef"):
    u = toUnicode(n); alias = {"minus": "-", "quoteright": "'"}.get(n)
    if n != ".notdef" and not (alias or len(u) == 1): continue
    p = TTGlyphPen(None); gs[n].draw(Cu2QuPen(p, .8, reverse_direction=True)); glyphs[n] = p.glyph(); metrics[n] = (int(round(gs[n].width)), 0)
    if n != ".notdef":
        if u and n not in ("quotesingle",): cmap[ord(u)] = n
        if alias: cmap[ord(alias)] = n
b = FontBuilder(1000, isTTF=True); b.setupGlyphOrder(list(glyphs)); b.setupCharacterMap(cmap); b.setupGlyf(glyphs)
b.setupHorizontalMetrics({k: (w, b.font["glyf"][k].xMin if hasattr(b.font["glyf"][k], "xMin") else 0) for k, (w, _) in metrics.items()})
b.setupHorizontalHeader(ascent=760, descent=-240); b.setupOS2(sTypoAscender=760, sTypoDescender=-240, usWinAscent=800, usWinDescent=260, usWeightClass=700)
b.setupNameTable({"familyName": "Distortion Master Fraktur", "styleName": "Bold", "copyright": "Based on Euler Fraktur Bold, Copyright (c) 1997, 2009, 2011 American Mathematical Society", "licenseDescription": "SIL Open Font License 1.1"})
b.setupPost(); b.save(R / "assets/DistortionMasterFraktur.ttf")
