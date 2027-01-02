// Reads a theme: lines such as "accent = #FF8000" or "toolbar = top" in an LTEXT of a plugin. No game here, so the tests can run it.
#pragma once
#include "core/Layout.h"
#include "core/Theme.h"

#include <string>
#include <string_view>
#include <vector>

namespace Theme
{
	struct File
	{
		std::string name;
		std::string font;      // a file in the folder of the fonts of Windows. Empty: the one of MOSAIC
		Palette palette;       // with the colours of MOSAIC where the theme has none
		Layout layout;         // the same
		std::vector<std::string> problems;   // for the log, each with its line
	};

	// A mistake in one line does not stop the others.
	File Parse(std::string_view text);

	std::vector<std::string_view> ColourNames();
	std::vector<std::string_view> LayoutNames();
}
