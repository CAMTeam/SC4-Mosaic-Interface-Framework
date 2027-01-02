// The region view in the style of MOSAIC: bars like those of a city, the window of a city, and the dialogs. The cities and the
// land are those of the game.
#pragma once
#include "core/Ui.h"
#include "dialogs/DialogFeature.h"
#include "region/RegionPanel.h"

#include <functional>

namespace Region
{
	class Feature
	{
	public:
		// `askForWork` must make the game call Work() soon, outside of drawing.
		Feature(Ui& ui, cIGZImGuiService& service, const IconSet& icons, std::function<void()> askForWork, std::function<void()> toggleSettings);

		// Call only while no city is open.
		void Render();
		void Work();
		// Call when a city opens, and while ImGui still exists.
		void Close();
		// True while the bars are on the screen and no dialog waits for the player.
		bool IsShown() const { return isShown_ && !isOriginal_ && !windows_.IsDialogOpen(); }

	private:
		void Do(cIGZWin& region, const City::Action& action);
		void Read(cIGZWin& region);

		Ui& ui_;
		std::function<void()> askForWork_;
		std::function<void()> toggleSettings_;
		City::Bar bar_;
		Panel panel_;
		Dialogs::Feature windows_;
		City::Texts texts_ = City::EnglishTexts();
		Population::NumberStyle style_;
		City::RegionStatus status_;
		City::Bar::Marks marks_;
		std::optional<CityWindow> city_;
		City::Action clicked_;
		uint64_t nextRead_ = 0;
		bool hasTexts_ = false;
		bool isOpen_ = false;       // at the last look
		bool isShown_ = false;
		bool isOriginal_ = false;   // the player asked for the original interface
		bool showsOriginal_ = false;
		bool asked_ = false;
		uint64_t askedAt_ = 0;
	};
}
