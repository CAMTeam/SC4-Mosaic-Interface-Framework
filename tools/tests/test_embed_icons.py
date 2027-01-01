"""Tests of embed_icons.py. Run: python tools/tests/test_embed_icons.py"""

import pathlib
import sys
import tempfile
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent))
import embed_icons  # noqa: E402


class EmbedTests(unittest.TestCase):
    def embed(self, files):
        with tempfile.TemporaryDirectory() as folder:
            for name, text in files.items():
                (pathlib.Path(folder) / name).write_text(text, encoding="utf-8")
            return embed_icons.embed(pathlib.Path(folder))

    def test_icons_are_sorted_and_unchanged(self):
        source = self.embed({"b.svg": '<svg id="2"/>', "a.svg": "<svg/>", "notes.txt": "no icon"})
        self.assertIn('{ "a", R"svg(<svg/>)svg" },\n\t{ "b", R"svg(<svg id="2"/>)svg" },', source)
        self.assertIn("kIconFileCount = 2;", source)

    def test_refused(self):
        for files in ({}, {"a.svg": "x" * (embed_icons.LONGEST_LITERAL + 1)}, {"a.svg": '<svg>)svg"</svg>'}):
            with self.assertRaises(SystemExit):
                self.embed(files)


if __name__ == "__main__":
    unittest.main()
