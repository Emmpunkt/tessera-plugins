#!/usr/bin/env python3
"""Write design/recipes/components/recipes/letters.h: the outlines of Tessera's own typeface, for a word drawn larger than
the screen's largest font (BigWord in pen.h). Only needed again when that font or the set of letters changes.

    pip install fonttools
    python3 tools/build_letters.py ../homeassistant_espscreen/fonts
"""
import sys
from pathlib import Path

from fontTools.ttLib import TTFont

SIGNS = ".,:;!?'\"-+%&/()°€$£–’“”"
PLAIN = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
MARKED = ("ÀÁÂÃÄÅÆÇÈÉÊËÌÍÎÏÐÑÒÓÔÕÖØÙÚÛÜÝÞßàáâãäåæçèéêëìíîïðñòóôõöøùúûüýþÿĀāĂăĄąĆćČčĎďĐđĒēĖėĘęĚěĞğĢģĪīĮįİıĶķĹĺĻļĽľŁłŃńŅņŇň"
          "ŌōŐőŒœŔŕŘřŚśŞşŠšŢţŤťŪūŮůŰűŲųŹźŻżŽžȘșȚț")
DIGITS = "0123456789.,:-+%°/€$£–"  # the screen's largest digits are a lighter cut than its words
OUT = Path(__file__).resolve().parent.parent / "design/recipes/components/recipes/letters.h"


class Face:
    """One cut: the glyphs it needs, each once; a letter with a mark is two of them."""

    def __init__(self, path, letters):
        self.font = TTFont(path)
        self.cmap, self.glyf = self.font.getBestCmap(), self.font["glyf"]
        assert self.font["head"].unitsPerEm == 2048 and self.font["OS/2"].sCapHeight == 1456, "another typeface"
        self.points, self.ends, self.shapes, self.index = [], [], [], {}
        self.parts, self.letters = [], []
        for c in sorted(set(letters + " "), key=ord):
            name = self.cmap[ord(c)]
            first = len(self.parts)
            self.take(name, 0, 0)
            self.letters.append((ord(c), self.font["hmtx"][name][0], first, len(self.parts) - first))

    def take(self, name, dx, dy):
        glyph = self.glyf[name]
        if glyph.isComposite():
            for part in glyph.components:
                assert not hasattr(part, "transform"), f"{name}: a turned or scaled part"
                self.take(part.glyphName, dx + part.x, dy + part.y)
            return
        if glyph.numberOfContours <= 0:
            return
        if name not in self.index:
            self.index[name] = len(self.shapes)
            first = len(self.ends)
            points, ends, flags = glyph.getCoordinates(self.glyf)
            base = len(self.points)
            self.points += [(x * 2 + (flag & 1), y) for (x, y), flag in zip(points, flags)]
            self.ends += [base + end + 1 for end in ends]
            self.shapes.append((base, first, len(ends)))
        self.parts.append((self.index[name], dx, dy))


def kerning(face):
    """How much closer two letters stand, as a table of left rows and right columns that are alike."""
    gpos, cmap = face.font["GPOS"].table, face.cmap
    lookups = sorted({i for f in gpos.FeatureList.FeatureRecord if f.FeatureTag == "kern" for i in f.Feature.LookupListIndex})

    def pair(a, b):
        a, b = cmap[ord(a)], cmap[ord(b)]
        for i in lookups:
            for table in gpos.LookupList.Lookup[i].SubTable:
                table = table.ExtSubTable if table.LookupType == 9 else table
                if table.LookupType != 2 or a not in table.Coverage.glyphs:
                    continue
                if table.Format == 1:
                    for r in table.PairSet[table.Coverage.glyphs.index(a)].PairValueRecord:
                        if r.SecondGlyph == b:
                            return getattr(r.Value1, "XAdvance", 0) or 0
                else:
                    r = table.Class1Record[table.ClassDef1.classDefs.get(a, 0)].Class2Record[table.ClassDef2.classDefs.get(b, 0)]
                    return getattr(r.Value1, "XAdvance", 0) or 0
        return 0

    grid = [[max(-127, min(127, round(pair(a, b) / 2))) for b in PLAIN] for a in PLAIN]
    rows, cols = sorted({tuple(r) for r in grid}), sorted(set(zip(*grid)))
    left = [rows.index(tuple(r)) for r in grid]
    right = [cols.index(c) for c in zip(*grid)]
    small = [[grid[left.index(r)][right.index(c)] for c in range(len(cols))] for r in range(len(rows))]
    return left, right, small


def lines(items, width=124):
    out, line = [], "   "
    for item in items:
        if len(line) + len(item) + 2 > width:
            out.append(line)
            line = "   "
        line += f" {item},"
    return "\n".join(out + [line])


def table(kind, name, items):
    return f"inline constexpr {kind} {name}[] = {{\n{lines(items)}\n}};\n"


def main():
    fonts = Path(sys.argv[1])
    faces = {"WORD": Face(fonts / "Roboto-500.ttf", PLAIN + SIGNS + MARKED), "DIGIT": Face(fonts / "Roboto-400.ttf", DIGITS)}
    left, right, small = kerning(faces["WORD"])
    text = ["""#pragma once
// The outlines of the screen's own typeface, written by tools/build_letters.py: BigWord (pen.h) draws a word from them that is
// larger than the screen's largest font. Copy it beside pen.h, which needs it.
// Roboto, Copyright 2011 The Roboto Project Authors (https://github.com/googlefonts/roboto-classic), SIL Open Font License 1.1
// (https://openfontlicense.org).
#include <cstddef>
#include <cstdint>

namespace esphome::recipes::letters {

inline constexpr int EM = 2048, CAP = 1456;
struct Point { int16_t x2, y; };                       // twice its x, and one more when it lies on the curve; y goes up
struct Shape { uint16_t point, contour, contours; };   // its first point, its first end in ENDS and how many
struct Part { uint16_t shape; int16_t dx, dy; };
struct Letter { uint16_t code, advance, part, parts; };
struct Face {
  const Point *points;
  const uint16_t *ends;
  const Shape *shapes;
  const Part *parts;
  const Letter *letters;
  int count;
};
"""]
    size = 0
    for name, f in faces.items():
        size += len(f.points) * 4 + len(f.ends) * 2 + len(f.shapes) * 6 + len(f.parts) * 6 + len(f.letters) * 8
        text += [table("Point", f"{name}_POINTS", [f"{{{x}, {y}}}" for x, y in f.points]),
                 table("uint16_t", f"{name}_ENDS", map(str, f.ends)),
                 table("Shape", f"{name}_SHAPES", ["{%d, %d, %d}" % s for s in f.shapes]),
                 table("Part", f"{name}_PARTS", ["{%d, %d, %d}" % p for p in f.parts]),
                 table("Letter", f"{name}_LETTERS", ["{%d, %d, %d, %d}" % x for x in f.letters]),
                 f"inline constexpr Face {name} = {{{name}_POINTS, {name}_ENDS, {name}_SHAPES, {name}_PARTS, {name}_LETTERS, {len(f.letters)}}};\n"]
    size += len(left) * 2 + len(small) * len(small[0])
    text += ["// How much closer two letters stand, in 1/1024 of the font's size, for A to Z, a to z and 0 to 9.",
             table("uint8_t", "KERN_LEFT", map(str, left)), table("uint8_t", "KERN_RIGHT", map(str, right)),
             f"inline constexpr int KERN_COLUMNS = {len(small[0])};",
             table("int8_t", "KERN", [str(v) for row in small for v in row]),
             "}  // namespace esphome::recipes::letters\n"]
    OUT.write_text("\n".join(text))
    print(f"{OUT.name}: {sum(len(f.letters) for f in faces.values())} letters, {size} bytes in the firmware")


if __name__ == "__main__":
    main()
