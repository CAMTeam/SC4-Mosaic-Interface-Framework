#include "dataviews/DataViewFeature.h"
#include "city/GameInterface.h"
#include "dataviews/DataViewReader.h"

void DataViews::Feature::Reset()
{
	panel_.Close();
	data_ = {};
	isLoaded_ = false;
	shown_ = 0;
}

void DataViews::Feature::Render(const City::Texts& texts, float bottom, float scale)
{
	if (isLoaded_) panel_.Draw(data_, texts, bottom, scale);
}

void DataViews::Feature::Work(City::GameInterface& game)
{
	if (panel_.Mode() != shown_) game.ShowDataView(panel_.Mode());
	// The game also changes it itself: a link in the text of an advisor opens a data view (0x007E7830), and the window of the
	// advisors closes it. So the list shows what the game has.
	shown_ = game.ShownDataView();
	panel_.Follow(shown_);
	if (!panel_.IsOpen() || isLoaded_) return;
	data_ = Load();
	isLoaded_ = true;
}
