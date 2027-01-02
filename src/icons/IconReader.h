// Finds the icons of a theme among the plugins.
#pragma once

class IconSet;

namespace IconReader
{
	// Replaces the icons for which a plugin has one. What cannot be used stays as it is, and the log says why.
	// Call when the game has started.
	void UseIconsOfTheme(IconSet& icons);
}
