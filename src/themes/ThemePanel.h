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

		// The theme that the player clicked, if any. It is in the middle of the screen, where no theme moves it.
		std::optional<uint32_t> Draw(const std::vector<Entry>& themes, uint32_t chosen, const City::Texts& texts, float scale);

	private:
		Movable movable_;
		bool open_ = false;
		bool isNew_ = false;   // opened since the last frame
	};
}
