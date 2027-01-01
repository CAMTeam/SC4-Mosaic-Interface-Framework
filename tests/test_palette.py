#!/usr/bin/env python3
"""Every colour of MOSAIC's windows is in the palette of src/core/Theme.h, so that one place changes all of them.

Run: python3 tests/test_palette.py
"""
import re
import unittest
from pathlib import Path

SOURCES = Path(__file__).resolve().parent.parent / "src"
PALETTE = SOURCES / "core" / "Theme.h"

# A colour written as numbers. One that is made from a variable, such as the colour of a graph of the game, is allowed.
NUMBER = r"\s*(?:0x[0-9A-Fa-f]+|[\d.]+f?)u?\s*"
WRITTEN_COLOUR = re.compile(rf"IM_COL32\({NUMBER},{NUMBER},{NUMBER},|\bImVec4(?:\s+\w+)?\s*[({{]{NUMBER},|ImColor\(|IM_COL32_(?:BLACK|WHITE)"
                            # A colour as one number, and the tip of ImGui, which has the colours of other plugins.
                            r"|\bImU32\s+\w+\s*=\s*0x|SetTooltip\(")


def written_colours(text):
    return [number for number, line in enumerate(text.splitlines(), 1) if WRITTEN_COLOUR.search(line)]


class PaletteTest(unittest.TestCase):
    def test_finds_a_written_colour(self):
        self.assertEqual(written_colours("a\ndraw(IM_COL32(1, 2, 3, 255));\nconst ImVec4 bad(0.9f, 0.3f, 0.3f, 1.0f);"), [2, 3])
        self.assertEqual(written_colours("IM_COL32(0xFF, 2, 3, 255)\nImVec4{ 0.9f, 0.3f }\nImU32 red = 0xFF0000FF;\nImGui::SetTooltip(text);"), [1, 2, 3, 4])
        self.assertEqual(written_colours("IM_COL32(rgb >> 16, 2, 3, 255) ImVec4(from.x, from.y)"), [])

    def test_colours_are_only_in_the_palette(self):
        self.assertTrue(written_colours(PALETTE.read_text(encoding="utf-8")))
        for path in sorted([*SOURCES.rglob("*.cpp"), *SOURCES.rglob("*.h")]):
            if path != PALETTE:
                with self.subTest(path=path.relative_to(SOURCES).as_posix()):
                    self.assertEqual(written_colours(path.read_text(encoding="utf-8")), [], "lines with a colour of their own")


if __name__ == "__main__":
    unittest.main()
