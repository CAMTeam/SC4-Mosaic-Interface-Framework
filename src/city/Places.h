// Computes where the bars and the windows are, from the layout of the theme and the size of the screen. No game and no ImGui
// here, so the tests can run it.
#pragma once
#include "core/Layout.h"

namespace City
{
	// At scale 1, for a game window 1080 pixels high.
	namespace BarSize
	{
		constexpr float kStatus = 40.0f;
		constexpr float kToolbar = 56.0f;   // its height
		constexpr float kGap = 6.0f;        // between two things
	}

	struct Box
	{
		float left = 0.0f, top = 0.0f, width = 0.0f, height = 0.0f;
		float Right() const { return left + width; }
		float Bottom() const { return top + height; }
	};

	// Where a window beside the toolbar can be.
	struct Room
	{
		float left = 0.0f, top = 0.0f, right = 0.0f, bottom = 0.0f;
		Theme::Side side = Theme::Side::Middle;
		bool hangs = false;   // from the toolbar at the top. Otherwise it stands on the one at the bottom

		// A window of this size, made smaller when it does not fit.
		Box Place(float width, float height) const;
	};

	// A window at the left or the right edge, between `top` and `bottom`.
	struct Column
	{
		Theme::Side side = Theme::Side::Left;
		float top = 0.0f, bottom = 0.0f;
	};

	struct Screen
	{
		float width = 0.0f, height = 0.0f, scale = 1.0f;
	};

	struct Places
	{
		Box status, toolbar, map;
		float top = 0.0f, bottom = 0.0f;   // between the bars
		Room windows, items;               // the items of an open tool are right beside the toolbar
		Column dataViews, population;
	};

	// `toolbarWidth`: what its buttons need. `mapSize`: also while the map is hidden.
	Places PlacesFor(const Theme::Layout& layout, const Screen& screen, float toolbarWidth, float mapSize, bool isMapOpen);
}
