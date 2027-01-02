"""Tests of build_theme.py. Run: python tools/tests/test_build_theme.py"""

import pathlib
import re
import struct
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import build_theme  # noqa: E402

ICON = '<svg viewBox="0 0 24 24"><path fill="#E8EAF0" d="M4 4h16v16H4z"/></svg>'


class ThemeTests(unittest.TestCase):
    def entries(self, files):
        with tempfile.TemporaryDirectory() as folder:
            for name, text in files.items():
                path = pathlib.Path(folder) / name
                path.parent.mkdir(exist_ok=True)
                path.write_bytes(text.encode("utf-8"))
            return build_theme.entries_of(pathlib.Path(folder))

    def refused(self, files, reason):
        with self.assertRaisesRegex(build_theme.ThemeError, reason):
            self.entries(files)

    def test_theme_and_icons(self):
        entries = self.entries({"theme.txt": "name = A", "fire.svg": ICON, "icons/police.svg": ICON, "notes.md": "no icon"})
        number = build_theme.theme_number("name = A", "")
        fire = build_theme.icon_key("fire", number)
        self.assertEqual(set(entries), {(build_theme.LTEXT, build_theme.THEME_GROUP, number), fire, build_theme.icon_key("police", number)})
        data = entries[fire]
        self.assertEqual(struct.unpack("<H", data[:2])[0], len(ICON))
        self.assertEqual(data[4:].decode("utf-16-le"), ICON)

    def test_every_theme_has_its_own_number(self):
        number = build_theme.theme_number
        self.assertEqual(number("; note\r\n Name =  My Theme \r\naccent = #112233", "a"), number("name=my theme", "b"))
        self.assertNotEqual(number("name = A", "a"), number("name = B", "a"))
        self.assertEqual(number("accent = #112233", "A"), number("name = a", ""))
        self.assertEqual(number("name = \naccent = #112233", "A"), number("", "A"))
        self.assertEqual(number("name = A\nname = B", ""), number("name = B", ""))

    def test_only_icons(self):
        self.assertEqual(set(self.entries({"fire.svg": ICON})), {build_theme.icon_key("fire")})

    def test_refused(self):
        self.refused({}, "theme.txt")
        self.refused({"flame.svg": ICON}, "flame.*fire")
        self.refused({"fire.svg": ICON, "icons/fire.svg": ICON}, "twice")
        self.refused({"fire.svg": "no icon"}, "not an SVG")
        self.refused({"fire.svg": ICON.replace("/></svg>", "/>" + " " * 70000 + "</svg>")}, "too long")
        for part in ('<linearGradient id="a"/>', "<text>A</text>", '<image href="a.png"/>', "<style>path{fill:red}</style>", '<g clip-path="url(#a)"/>', '<use href="#a"/>',
                     '<symbol id="a"/>', '< style>.a{}</style>', '<g clip-path = "url(#a)"/>', '<g style="filter:url(#a)"/>'):
            self.refused({"fire.svg": ICON.replace("</svg>", part + "</svg>")}, "fire.svg")

    def test_colours(self):
        for colour in ("#fff", "#E8EAF0", "none", "currentColor", "rgb(1, 2, 3)", "red"):
            self.entries({"fire.svg": ICON.replace("#E8EAF0", colour)})
        for colour in ("transparent", "orange", "RED", "rgba(1,2,3,0.5)", "#E8EAF080", "url(#a)"):
            self.refused({"fire.svg": ICON.replace("#E8EAF0", colour)}, "colour")
        self.refused({"fire.svg": ICON.replace('fill="#E8EAF0"', 'style="stroke:orange;fill:#FFF"')}, "orange")

    def test_allowed(self):
        inside = ('<!-- <style>.a{}</style> --><title>A</title><metadata>filter</metadata>'
                  '<g inkscape:mask="a" mask="none" style="fill-rule:evenodd;stroke-width:2;filter:none"/>')
        self.entries({"fire.SVG": ICON.replace("</svg>", inside + "</svg>")})

    def test_same_numbers_as_the_dll(self):
        reader = (ROOT / "src/themes/ThemeReader.cpp").read_text(encoding="utf-8")
        for number in (build_theme.ICON_GROUP, build_theme.THEME_GROUP, build_theme.LTEXT):
            self.assertIn(f"0x{number:08X}", reader)
        # tests/city_interface_test.cpp has the same one.
        self.assertEqual(build_theme.icon_key("fire")[2], 0x8EAB16D9)

    def test_every_icon_has_a_number_of_its_own_in_the_guide(self):
        names = build_theme.icon_names()
        self.assertEqual(len({build_theme.icon_key(name) for name in names}), len(names))
        guide = (ROOT / "docs/theme-icons.md").read_text(encoding="utf-8")
        rows = re.findall(r"^\| `(\w+)` \| `0x(\w{8})` \|", guide, re.M)
        self.assertEqual(rows, [(name, f"{build_theme.icon_key(name)[2]:08X}") for name in names])

    def test_the_icons_of_mosaic_are_allowed(self):
        entries = build_theme.entries_of(ROOT / "icons")
        self.assertEqual(len(entries), len(build_theme.icon_names()))


if __name__ == "__main__":
    unittest.main()
