// Draws the population panel with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "city/Places.h"
#include "population/PopulationModel.h"

namespace Population
{
	class Panel
	{
	public:
		explicit Panel(bool startsOpen) : open_(startsOpen) {}

		// `ownButton`: show a button to open the panel while it is closed. 
		// `place`: where the panel is until the player moves it. It is never above `barsEnd`, where the bars at the top end.
		void Draw(const View& view, const Texts& texts, float scale, bool ownButton, const City::Column& place, float barsEnd = 0.0f);
		// Without bars at the top of the screen.
		static float StandardTop(float scale);
		void Toggle() { open_ = !open_; }

	private:
		void DrawOpenButton(float scale, Theme::Side side);
		void DrawWindow(const View& view, const Texts& texts, float scale, const City::Column& place, float barsEnd);

		bool open_;
	};
}
