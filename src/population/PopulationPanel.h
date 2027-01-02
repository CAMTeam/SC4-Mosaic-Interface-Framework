// Draws the population panel with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "core/Layout.h"
#include "population/PopulationModel.h"

namespace Population
{
	class Panel
	{
	public:
		explicit Panel(bool startsOpen) : open_(startsOpen) {}

		// `ownButton`: show a button to open the panel while it is closed. `top`: where the panel is until the player moves it, and
		// again when this changes.
		void Draw(const View& view, const Texts& texts, float scale, bool ownButton, Theme::Side side, float top);
		// Without bars at the top of the screen.
		static float StandardTop(float scale);
		void Toggle() { open_ = !open_; }

	private:
		void DrawOpenButton(float scale, Theme::Side side);
		void DrawWindow(const View& view, const Texts& texts, float scale, Theme::Side side, float top);

		bool open_;
		float top_ = -1.0f;   // the last one
	};
}
