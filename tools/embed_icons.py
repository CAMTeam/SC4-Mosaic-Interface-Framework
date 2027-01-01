"""Writes the SVG icons into a C++ source, so that they are inside SC4Mosaic.dll.

Usage: python tools/embed_icons.py <folder of .svg files> <output .cpp>
The name of an icon is the name of its file. CMakeLists.txt runs this when an icon changes.
"""

import pathlib
import sys

# A longer string literal is refused by Visual C++ (error C2026).
LONGEST_LITERAL = 16000
DELIMITER = "svg"


def embed(folder):
    lines = ["// Made by tools/embed_icons.py: do not edit.", '#include "icons/IconFiles.h"', "",
             "const IconFile kIconFiles[] = {"]
    files = sorted(folder.glob("*.svg"))
    if not files:
        raise SystemExit(f"No .svg files in {folder}")
    for path in files:
        svg = path.read_text(encoding="utf-8")
        if len(svg) > LONGEST_LITERAL or f"){DELIMITER}\"" in svg:
            raise SystemExit(f"{path.name} cannot be written as a C++ string")
        lines.append(f'\t{{ "{path.stem}", R"{DELIMITER}({svg}){DELIMITER}" }},')
    lines += ["};", f"const std::size_t kIconFileCount = {len(files)};", ""]
    return "\n".join(lines)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    output = pathlib.Path(sys.argv[2])
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(embed(pathlib.Path(sys.argv[1])), encoding="utf-8", newline="\n")
