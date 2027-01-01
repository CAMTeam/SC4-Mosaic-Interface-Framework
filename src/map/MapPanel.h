// Draws the small map with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "imgui.h"
#include "map/MapModel.h"

#include <array>
#include <optional>

namespace Map
{
	struct View
	{
		ImTextureID picture = {};        // none while the first picture is being made
		uint32_t turn = 0;
		bool hasCorners = false;
		std::array<Point, 4> corners;    // what the screen shows, on the city from 0 to 1
	};

	class Panel
	{
	public:
		void Toggle() { open_ = !open_; }
		bool IsOpen() const { return open_; }

		// What the map takes at the right of the screen, 0 while it is hidden.
		float Reserved(float scale) const;
		// `bottom`: the map ends above it. Returns where on the city the player wants to look, from 0 to 1.
		std::optional<Point> Draw(const View& view, float bottom, float scale);

	private:
		bool open_ = true;
	};
}
