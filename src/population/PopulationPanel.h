// Draws the population panel with ImGui. It knows nothing of the game: tests/preview.cpp draws it without one.
#pragma once
#include "population/PopulationModel.h"

namespace Population
{
	class Panel
	{
	public:
		explicit Panel(bool startsOpen) : open_(startsOpen) {}

		void Draw(const View& view, const Texts& texts, float scale);

	private:
		void DrawOpenButton(float scale);
		void DrawWindow(const View& view, const Texts& texts, float scale);

		bool open_;
	};
}
