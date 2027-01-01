// The icons of the icons folder, as text. tools/embed_icons.py writes the source with them at build time.
#pragma once
#include <cstddef>

struct IconFile
{
	const char* name;
	const char* svg;
};

extern const IconFile kIconFiles[];
extern const std::size_t kIconFileCount;
