// The region view: its windows in the style of MOSAIC. The cities and the land are those of the game.
#pragma once
#include "core/Ui.h"
#include "dialogs/DialogFeature.h"

#include <functional>

namespace Region
{
	class Feature
	{
	public:
		// `askForWork` must make the game call Work() soon, outside of drawing.
		Feature(Ui& ui, cIGZImGuiService& service, std::function<void()> askForWork);

		// Call only while no city is open.
		void Render();
		void Work();
		// Call when a city opens, and while ImGui still exists.
		void Close();

	private:
		Ui& ui_;
		std::function<void()> askForWork_;
		Dialogs::Feature windows_;
		bool asked_ = false;
		uint64_t askedAt_ = 0;
	};
}
