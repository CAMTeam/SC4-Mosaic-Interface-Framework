// Draws the window of a city in the region view, and the legend of the map of the networks. It knows nothing of the game:
// tests/preview.cpp draws it without one.
#pragma once
#include "city/CityBar.h"

namespace Region
{
	// The buttons of the original window of a city, UI scripts 0xCA539340 and 0x0A8CD184.
	namespace CityButton
	{
		constexpr uint32_t kPlay = 0x4A560000, kClose = 0x4A560001, kImport = 0x4A560002, kDelete = 0x4A560003;
	}

	struct CityWindow
	{
		City::RegionalCity city;
		City::Box original;      // on the screen. It is under the window of MOSAIC and must not be seen
		bool canDelete = false;
	};

	// Where the window of a city of this size is. Its lower edge is that of the original, which is at the middle of the chosen
	// place: a second click there plays the city. It covers what is seen of the original and is not above `top` when there is room.
	// Its own lower edge is not below `bottom`; the original may be.
	City::Box PlaceCity(const City::Box& original, float width, float height, float screenWidth, float top, float bottom);

	class Panel
	{
	public:
		explicit Panel(const IconSet& icons) : icons_(icons) {}

		// Call in every frame without a city.
		void HideCity() { hadCity_ = false; }
		// `isBehind`: a dialog waits for the player. Returns the button that was clicked, 0 for none.
		uint32_t DrawCity(const CityWindow& window, const City::Texts& texts, float scale, float top, float bottom, bool isBehind = false);
		// In the corner at the right, over `bottom`.
		void DrawLegend(const City::Texts& texts, float scale, float bottom);

	private:
		const IconSet& icons_;
		bool hadCity_ = false;   // in the last frame
	};
}
