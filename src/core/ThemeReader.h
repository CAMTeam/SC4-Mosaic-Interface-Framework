// Finds the theme of the player among the plugins.
#pragma once
#include <string>

namespace Theme
{
	// Sets the palette, writes the name and the mistakes of the theme to the log and returns its font file, if it has one.
	// Without a theme nothing changes. Call when the game has started, before the first window is drawn.
	std::string Use();
}
