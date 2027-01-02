// Draws the settings of MOSAIC with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "city/Tools.h"
#include "core/Movable.h"
#include "themes/ThemeList.h"

#include <optional>

namespace Themes
{
	class Panel
	{
	public:
		void Toggle() { open_ = !open_; isNew_ = true; }
		void Close() { open_ = false; }
		bool IsOpen() const { return open_; }

		// What the player clicked, if anything.
		struct Choice
		{
			std::optional<uint32_t> theme;
			std::optional<Theme::Edge> bars;
		};
		// It is in the middle of the screen, where no choice moves it.
		Choice Draw(const std::vector<Entry>& themes, uint32_t chosen, Theme::Edge bars, const City::Texts& texts, float scale);

	private:
		Movable movable_;
		bool open_ = false;
		bool isNew_ = false;   // opened since the last frame
	};
}
