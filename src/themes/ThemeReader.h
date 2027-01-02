// Finds the themes among the plugins. Call when the game has started, and not while the screen is drawn.
#pragma once
#include "themes/ThemeList.h"

class IconSet;

namespace Themes
{
	// Every theme that is installed, without order and without MOSAIC.
	std::vector<Entry> ReadAll();
	// Replaces the icons for which a plugin or the theme has one. What cannot be used stays as it is, and the log says why.
	void ReplaceIcons(IconSet& icons, uint32_t theme);
}
