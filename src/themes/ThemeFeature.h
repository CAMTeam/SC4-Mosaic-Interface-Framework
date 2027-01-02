// The settings of MOSAIC in the game: finds the themes and uses the one that the player chooses, at once.
#pragma once
#include "core/Ui.h"
#include "icons/IconSet.h"
#include "themes/ThemePanel.h"

#include <functional>

namespace Themes
{
	class Feature
	{
	public:
		// Uses the theme `chosen` with the bars at `bars`. `askForWork` must make the game call Work() soon, outside of drawing.
		Feature(Ui& ui, uint32_t chosen, Theme::Edge bars, std::function<void()> askForWork);

		// Those of the theme. Every window draws them from here, so they change everywhere.
		const IconSet& Icons() const { return icons_; }
		void Toggle() { panel_.Toggle(); }
		void Close() { panel_.Close(); }

		void Render();
		void Work();

	private:
		void Use(uint32_t id);

		Ui& ui_;
		std::function<void()> askForWork_;
		IconSet icons_;
		Panel panel_;
		City::Texts texts_;
		std::vector<Entry> themes_;
		uint32_t chosen_ = kStandard;
		Theme::Edge bars_;
		Panel::Choice wanted_;
	};
}
