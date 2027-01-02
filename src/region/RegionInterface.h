// The original interface of the region view: hides it, brings it back, reads it and uses its functions.
#pragma once
#include "region/RegionPanel.h"

#include <optional>

class cIGZWin;

namespace Region
{
	// Never call these while the screen is drawn.
	namespace Interface
	{
		// The window of the region view. Null while the game shows something else, such as the picture of a city that loads.
		cIGZWin* Window();
		// Hides the toolbars of the original, which the game shows again after some of its functions.
		void Hide(cIGZWin& region);
		void Show(cIGZWin& region);

		bool Read(City::RegionData& data);
		City::Bar::Marks ReadMarks(cIGZWin& region);
		// Nothing while no city is chosen.
		std::optional<CityWindow> ReadCity(cIGZWin& region, Population::NumberStyle style);

		// As a click on the button of the original. The game does it a little later.
		void Press(cIGZWin& region, uint32_t button);
		// The same for a button that can be on or off.
		void Switch(cIGZWin& region, uint32_t button);

		// These are drawn by MOSAIC and need no mirror.
		std::span<const uint32_t> OwnWindows();
	}
}
