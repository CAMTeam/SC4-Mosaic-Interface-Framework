"""Checks that the DLL and the LTEXT files agree on every text. Run: python tests/test_locale_texts.py"""

import pathlib
import re
import unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
LTEXT_TYPE = 0x2026960B
LANGUAGE_OFFSETS = {"en": 0x00, "it": 0x05}


def source(name, folder="population"):
    return (ROOT / "src" / folder / name).read_text(encoding="utf-8")


def between(text, start, end):
    return text.split(start, 1)[1].split(end, 1)[0]


def base_group():
    return int(re.search(r"kTextGroup = (0x\w+)", source("Locale.cpp", "core")).group(1), 16)


def population_texts():
    """{name: (instance, English text)} from the C++ sources, which keep the three lists in one order."""
    names = re.findall(r"\w+", between(source("PopulationTexts.h"), "enum class Text : std::size_t", "};"))[:-1]
    reader = source("PopulationReader.cpp")
    instances = [int(x, 16) for x in re.findall(r"0x\w+", between(reader, "kTextInstances[] = {", "}"))]
    english = re.findall(r'"([^"]*)"', between(source("PopulationModel.cpp"), "Texts Population::EnglishTexts()", "};"))
    assert len(names) == len(instances) == len(english)
    return dict(zip(names, zip(instances, english)))


def city_texts():
    rows = re.findall(r'^CITY_TEXT\((\w+), (0x\w+), "([^"]*)"\)$', source("CityTexts.def", "city"), re.M)
    return {name: (int(instance, 16), english) for name, instance, english in rows}


def dll_texts():
    """{"Window - Name": (instance, English text)} as in the names of the LTEXT files."""
    texts = {f"Population - {name}": value for name, value in population_texts().items()}
    texts.update({f"City - {name}": value for name, value in city_texts().items()})
    return texts


def locale_texts(language):
    """{instance: (type, group, text, name in the file name)}"""
    entries = {}
    for path in (ROOT / "data" / f"SC4Mosaic_Locale_{language}" / "LTEXT").glob("*.txt"):
        kind, group, instance = (int(x, 16) for x in path.with_name(path.name + ".TGI").read_text().split())
        entries[instance] = (kind, group, path.read_text(encoding="utf-8"), path.name.split(" (")[0])
    return entries


class LocaleTests(unittest.TestCase):
    def test_every_text_is_in_every_language(self):
        base, texts = base_group(), dll_texts()
        self.assertEqual(len({instance for instance, _ in texts.values()}), len(texts), "an instance is used twice")
        for language, offset in LANGUAGE_OFFSETS.items():
            entries = locale_texts(language)
            self.assertEqual(set(entries), {instance for instance, _ in texts.values()}, language)
            for name, (instance, _) in texts.items():
                kind, group, text, file_name = entries[instance]
                self.assertEqual((kind, group, file_name), (LTEXT_TYPE, base + offset, name), language)
                self.assertTrue(text.strip(), f"{language}: {name} is empty")

    def test_built_in_english_is_the_english_file(self):
        texts = dll_texts()
        entries = locale_texts("en")
        for name, (instance, english) in texts.items():
            self.assertEqual(entries[instance][2], english, name)


if __name__ == "__main__":
    unittest.main()
