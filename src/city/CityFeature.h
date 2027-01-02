// The city interface in the game: draws the bars instead of the original interface.
#pragma once
#include "budget/BudgetFeature.h"
#include "catalogue/CatalogueFeature.h"
#include "city/CityBar.h"
#include "city/GameInterface.h"
#include "core/Pace.h"
#include "core/Taskbar.h"
#include "core/Ui.h"
#include "dataviews/DataViewFeature.h"
#include "dialogs/DialogFeature.h"
#include "map/MapFeature.h"
#include "statistics/StatisticsFeature.h"

#include <functional>

class cISC4City;

namespace City
{
	class Feature
	{
	public:
		// `askForWork` must make the game call Work() soon, outside of drawing.
		Feature(Ui& ui, cIGZImGuiService& service, const IconSet& icons, std::function<void()> askForWork, std::function<void()> togglePopulation,
			std::function<void()> toggleSettings);

		// nullptr when no city is open.
		void SetCity(cISC4City* city);
		void Render();
		// Hides the original interface and does what the player clicked. Call right before the game draws.
		void Work();
		// True while the bars are on the screen.
		bool IsShown() const { return ready_ && !original_; }
		// True before the city is founded, when the player is god.
		bool IsNewCity() const { return ready_ && !status_.founded; }
		// True while a dialog waits for the player.
		bool IsDialogOpen() const { return dialogs_.IsDialogOpen(); }
		const City::Places& Places() const { return places_; }
		// Releases the textures. Call while ImGui still exists.
		void ReleaseTextures();

	private:
		static constexpr uint64_t kRefreshMilliseconds = 250;   // days go by quickly at the highest speed

		void Act();
		void Refresh(cISC4City& city);
		void AskForWork();
		// The windows over the toolbar: they are all in the same place.
		void CloseWindows();
		void Do(const Action& action);

		Ui& ui_;
		std::function<void()> askForWork_;
		std::function<void()> togglePopulation_;
		std::function<void()> toggleSettings_;
		const IconSet& icons_;
		Bar bar_;
		Catalogue::Feature catalogue_;
		Map::Feature map_;
		Budget::Feature budget_;
		Statistics::Feature statistics_;
		DataViews::Feature dataViews_;
		Dialogs::Feature dialogs_;
		GameInterface game_;
		Texts texts_ = EnglishTexts();
		Status status_;
		Population::NumberStyle style_;
		cISC4City* city_ = nullptr;
		Pace refreshing_{ kRefreshMilliseconds };
		Action clicked_;
		City::Places places_;
		BarSpace barSpace_;
		bool ready_ = false;
		bool original_ = false;   // the player asked for the original interface
		bool asked_ = false;
		bool working_ = false;
	};
}
