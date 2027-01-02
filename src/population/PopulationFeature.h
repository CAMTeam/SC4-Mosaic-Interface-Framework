// The population panel in the game: reads the city every second and draws the panel every frame.
#pragma once
#include "core/Ui.h"
#include "population/PopulationPanel.h"
#include "population/PopulationReader.h"

#include <optional>

namespace Population
{
	class Feature
	{
	public:
		Feature(Ui& ui, bool startsOpen);

		// nullptr when no city is open.
		void SetCity(cISC4City* city);
		// `top`: where the panel is until the player moves it. Nothing: without bars at the top.
		void Render(std::optional<float> top = {});
		void Toggle() { panel_.Toggle(); }
		// The status bar opens the panel too: then the panel's own button is not needed.
		void ShowOwnButton(bool show) { ownButton_ = show; }

	private:
		void Refresh(cISC4City& city);

		Ui& ui_;
		Panel panel_;
		Texts texts_ = EnglishTexts();
		View view_;
		NumberStyle style_;
		cISC4City* city_ = nullptr;
		uint64_t nextRefresh_ = 0;
		bool ready_ = false;
		bool ownButton_ = true;
	};
}
