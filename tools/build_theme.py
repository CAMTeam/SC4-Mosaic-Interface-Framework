"""Makes the .dat of a theme from a folder.

Usage: python tools/build_theme.py <folder> [-o MyTheme.dat]

The folder has a theme.txt, .svg files, or both. The .svg files can be in a folder "icons" inside it. The name of a file is
the name of the icon that it replaces, such as fire.svg: see the folder icons and docs/theme-icons.md. What is not there
stays as in MOSAIC. docs/themes.md says what the files may have.

Requires Python 3.8+ and no third-party modules.
"""

import argparse
import pathlib
import re
import sys

import build_dat

LTEXT = build_dat.TYPE_LTEXT
THEME_GROUP = 0xDFA10FE8                 # src/themes/ThemeReader.cpp
ICON_GROUP = 0x8F24023E                 # the same: icons without a theme
LONGEST_TEXT = 60000                     # characters: an LTEXT has room for 65535, and IconSet takes no more than this

# What MOSAIC does not draw. A part of the icon would be missing without a word.
NOT_DRAWN = re.compile(r"<\s*(linearGradient|radialGradient|text|image|style|use|symbol|pattern|filter|mask|clipPath)\b"
                       r"|(?<![\w:-])(clip-path|mask|filter)\s*[=:](?!\s*[\"']?\s*none)")
NOTE = re.compile(r"<!--.*?(?:-->|\Z)", re.S)
COLOUR = re.compile(r"(?<![\w:-])(?:fill|stroke)\s*(?:=\s*[\"']|:)\s*([^\"';]*)")
# The others become grey in MOSAIC.
KNOWN_COLOUR = re.compile(r"none|currentColor|#[0-9A-Fa-f]{3}|#[0-9A-Fa-f]{6}|rgb\(\s*\d+%?\s*,\s*\d+%?\s*,\s*\d+%?\s*\)"
                          r"|red|green|blue|yellow|cyan|magenta|black|gr[ae]y|white")


class ThemeError(Exception):
    pass


def icon_names():
    return sorted(path.stem for path in (pathlib.Path(__file__).resolve().parent.parent / "icons").glob("*.svg"))


def number_of(name):
    """The FNV-1a hash, as IconSet::InstanceOf."""
    number = 0x811C9DC5
    for letter in name.encode("utf-8"):
        number = (number ^ letter) * 0x01000193 & 0xFFFFFFFF
    return number


def theme_number(text, folder_name):
    """Every theme has an Instance of its own, which also is the Group of its icons. It comes from the name, so the next
    version of a theme has the same one and the choice of the player stays."""
    found = re.findall(r"^[ \t]*name[ \t]*=[ \t]*([^ \t\r\n].*?)[ \t\r]*$", text, re.M | re.I)   # the last one counts, as in the DLL
    return number_of("MOSAIC theme " + (found[-1] if found else folder_name).lower())


def icon_key(name, group=ICON_GROUP):
    """Type, Group and Instance."""
    return LTEXT, group, number_of(name)


def check_icon(path, text):
    text = NOTE.sub("", text)
    if not re.search(r"<svg\b.*</svg>", text, re.S):
        raise ThemeError(f"{path.name} is not an SVG file")
    found = NOT_DRAWN.search(text)
    if found:
        raise ThemeError(f"{path.name} has {found.group(0).strip()}: only shapes in plain colours are drawn. Change it in your "
                         "drawing program: turn texts into paths and remove gradients, also unused ones (Inkscape: File, "
                         "Clean Up Document).")
    for colour in COLOUR.findall(text):
        if not KNOWN_COLOUR.fullmatch(colour.strip()):
            raise ThemeError(f"{path.name} has the colour {colour.strip()}: write it as #RRGGBB, or none for no colour")


def read_text(path):
    text = path.read_text(encoding="utf-8-sig")
    if len(text) > LONGEST_TEXT:
        raise ThemeError(f"{path.name} is too long: {len(text)} characters, {LONGEST_TEXT} are possible")
    return text


def svg_files(folder):
    return sorted(path for path in folder.iterdir() if path.suffix.lower() == ".svg") if folder.is_dir() else []


def entries_of(folder):
    """{(type, group, instance): data}"""
    entries = {}
    theme = folder / "theme.txt"
    group = ICON_GROUP
    if theme.is_file():
        text = read_text(theme)
        group = theme_number(text, folder.name)
        entries[(LTEXT, THEME_GROUP, group)] = build_dat.encode_ltext(text)
    names = icon_names()
    for path in svg_files(folder) + svg_files(folder / "icons"):
        if path.stem not in names:
            raise ThemeError(f"MOSAIC has no icon with the name {path.stem}. It has: {', '.join(names)}")
        key = icon_key(path.stem, group)
        if key in entries:
            raise ThemeError(f"{path.name} is there twice")
        text = read_text(path)
        check_icon(path, text)
        entries[key] = build_dat.encode_ltext(text)
    if not entries:
        raise ThemeError(f"{folder} has no theme.txt and no .svg files")
    return entries


def main():
    parser = argparse.ArgumentParser(description="Makes the .dat of a MOSAIC theme from a folder.")
    parser.add_argument("folder", type=pathlib.Path)
    parser.add_argument("-o", "--output", type=pathlib.Path, help="default: the name of the folder, beside it")
    arguments = parser.parse_args()
    folder = arguments.folder.resolve()
    output = arguments.output or folder.parent / (folder.name + ".dat")
    try:
        entries = entries_of(folder)
    except (ThemeError, UnicodeDecodeError) as error:
        raise SystemExit(f"error: {error}")
    build_dat.write_dbpf(entries, str(output))
    themes = [instance for _, group, instance in entries if group == THEME_GROUP]
    name = f"theme 0x{themes[0]:08X}, " if themes else ""
    print(f"{output}: {name}{len(entries) - len(themes)} icons")


if __name__ == "__main__":
    sys.exit(main())
