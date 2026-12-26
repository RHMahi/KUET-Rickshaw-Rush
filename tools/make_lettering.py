#!/usr/bin/env python3
"""Makes assets/fonts/RickshawLettering.ttf: the game's painted Bangla words.

SFML places letters one after another, but Bangla letters change shape and
position next to each other. So each phrase is shaped here once and stored as a
single glyph (U+E000 and up), which any version of SFML can draw.

  pip install fonttools uharfbuzz skia-pathops
  python3 tools/make_lettering.py Galada-Regular.ttf   (from Google Fonts, OFL)

The order of PHRASES must match enum class Phrase in include/Ui.h.
"""
import sys
from pathlib import Path

import pathops
import uharfbuzz as hb
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont

PHRASES = [
    "কুয়েট রিকশা রাশ",   # Logo: KUET Rickshaw Rush
    "মায়ের দোয়া",        # Blessing: "mother's prayers", painted on many rickshaws
    "চলো মামা!",         # LetsGo
    "গ্যারেজ",            # Garage
    "নিজের রুট",          # OwnRoute
    "একটু থামি",          # ShortStop
    "সাবাশ মামা!",        # WellDone
    "আহা রে!",           # OhNo
    "চালানোর নিয়ম",      # HowToDrive
    "স্পেশাল মিশন",       # Specials, then one for each special ride:
    "পরীক্ষার ৫ মিনিট",    # 5 minutes to the exam
    "গরম চা",            # hot tea
    "বৃষ্টির দিন",         # rainy day
    "মামা বনাম মামা",     # Mama vs Mama
    "রাতের হল",          # the halls at night
    "কনভোকেশন",          # convocation
]


def main(source: Path) -> None:
    font = TTFont(source)
    glyphs, units = font.getGlyphSet(), font["head"].unitsPerEm
    shaper = hb.Font(hb.Face(source.read_bytes()))

    def empty():
        return TTGlyphPen(None).glyph()

    shapes, widths, cmap = {".notdef": empty(), "space": empty()}, {".notdef": 500, "space": 250}, {32: "space"}
    for i, phrase in enumerate(PHRASES):
        buffer = hb.Buffer()
        buffer.add_str(phrase)
        buffer.guess_segment_properties()
        hb.shape(shaper, buffer)
        path, x = pathops.Path(), 0
        for info, place in zip(buffer.glyph_infos, buffer.glyph_positions):
            name = font.getGlyphName(info.codepoint)
            if name == ".notdef":
                sys.exit(f"{source.name} has no letter for part of {phrase!r}")
            shift = (1, 0, 0, 1, x + place.x_offset, place.y_offset)
            glyphs[name].draw(TransformPen(path.getPen(glyphSet=glyphs), shift))
            x += place.x_advance
        path.simplify(fix_winding=True, keep_starting_points=False)   # letters overlap; outlines must not
        pen = TTGlyphPen(None)
        path.draw(Cu2QuPen(pen, 1.0))
        name = f"phrase{i}"
        shapes[name], widths[name], cmap[0xE000 + i] = pen.glyph(), x, name

    out = FontBuilder(units, isTTF=True)
    out.setupGlyphOrder(list(shapes))
    out.setupCharacterMap(cmap)
    out.setupGlyf(shapes)
    out.setupHorizontalMetrics({name: (width, out.font["glyf"][name].xMin if hasattr(out.font["glyf"][name], "xMin") else 0)
                                for name, width in widths.items()})
    out.setupHorizontalHeader(ascent=font["hhea"].ascent, descent=font["hhea"].descent)
    out.setupNameTable({"familyName": "Rickshaw Lettering", "styleName": "Regular",
                        "copyright": font["name"].getDebugName(0) or "",
                        "licenseDescription": "SIL Open Font License 1.1. Made from Galada."})
    out.setupOS2(sTypoAscender=font["hhea"].ascent, sTypoDescender=font["hhea"].descent)
    out.setupPost()
    target = Path(__file__).resolve().parent.parent / "assets/fonts/RickshawLettering.ttf"
    out.save(target)
    print(f"{target}: {len(PHRASES)} phrases, {target.stat().st_size} bytes")


if __name__ == "__main__":
    main(Path(sys.argv[1]))
