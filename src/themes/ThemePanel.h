// Draws the settings of MOSAIC with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "city/Tools.h"
#include "icons/IconSet.h"
#include "themes/ThemeList.h"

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
		// The button that opens it where there is no toolbar. `taken`: the windows that it must not cover.
		void DrawButton(const IconSet& icons, const City::Texts& texts, std::span<const City::Box> taken, float scale);

	private:
		bool open_ = false;
		bool isNew_ = false;   // opened since the last frame
		std::optional<City::Box> button_;
	};
}
