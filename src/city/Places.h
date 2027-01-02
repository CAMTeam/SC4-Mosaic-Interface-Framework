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
		constexpr float kTaskbar = 48.0f;   // kept free at least, also for one that hides by itself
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
		float taskbar = 0.0f;   // its height at the lower edge. It follows the scaling of Windows, not the one of MOSAIC
	};

	struct Places
	{
		Box status, toolbar, map;
		float top = 0.0f, bottom = 0.0f;   // between the bars
		Room windows, items;               // the items of an open tool are right beside the toolbar
		Column dataViews, population;      // the population panel begins there
	};

	struct Span
	{
		int top = 0, bottom = 0;
	};
	// How far down a window of the game must go to be between the bars, or up when it is below zero. `seen`: the part of `whole`
	// that is not invisible. `top` is 0 without a bar there: then the game may put a window over that edge.
	int WayOutOfBars(const Span& whole, const Span& seen, int top, int bottom);

	// `toolbarWidth`: what its buttons need. `mapSize`: also while the map is hidden.
	Places PlacesFor(const Theme::Layout& layout, const Screen& screen, float toolbarWidth, float mapSize, bool isMapOpen);
}
