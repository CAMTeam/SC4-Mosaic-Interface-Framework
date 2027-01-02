#include "dataviews/DataViewFeature.h"
#include "city/GameInterface.h"
#include "dataviews/DataViewReader.h"

#include <utility>

void DataViews::Feature::Reset()
{
	panel_.Close();
	data_ = {};
	isLoaded_ = false;
	shown_ = 0;
	isMapOpen_ = togglesMap_ = false;
}

void DataViews::Feature::Render(const City::Texts& texts, const City::Column& column, float scale)
{
	if (isLoaded_ && panel_.Draw(data_, texts, isMapOpen_, column, scale)) togglesMap_ = true;
}

void DataViews::Feature::Work(City::GameInterface& game)
{
	if (panel_.Mode() != shown_) game.ShowDataView(panel_.Mode());
	// The map is a part of the window of the list.
	if (std::exchange(togglesMap_, false) || (isMapOpen_ && !panel_.IsOpen())) game.ShowDataViewMap(!isMapOpen_);
	isMapOpen_ = game.IsDataViewMapShown();
	// The game also changes it itself: a link in the text of an advisor opens a data view (0x007E7830), and the window of the
	// advisors closes it. So the list shows what the game has.
	shown_ = game.ShownDataView();
	panel_.Follow(shown_);
	if (!panel_.IsOpen() || isLoaded_) return;
	data_ = Load();
	isLoaded_ = true;
}
