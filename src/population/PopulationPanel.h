// Draws the population panel with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "population/PopulationModel.h"

namespace Population
{
	class Panel
	{
	public:
		explicit Panel(bool startsOpen) : open_(startsOpen) {}

		// `ownButton`: show a button to open the panel while it is closed.
		void Draw(const View& view, const Texts& texts, float scale, bool ownButton = true);
		void Toggle() { open_ = !open_; }

	private:
		void DrawOpenButton(float scale);
		void DrawWindow(const View& view, const Texts& texts, float scale);

		bool open_;
	};
}
