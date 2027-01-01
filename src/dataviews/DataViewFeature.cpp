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
	if (panel_.IsOpen() && !isLoaded_)
	{
		data_ = Load();
		isLoaded_ = true;
	}
	// The game turns it off itself, for example when it opens the advisors.
	if (shown_ != 0 && !game.IsDataViewShown())
	{
		if (panel_.Mode() == shown_) panel_.TurnOff();
		shown_ = 0;
	}
	if (panel_.Mode() == shown_) return;
	game.ShowDataView(panel_.Mode());
	shown_ = panel_.Mode();
}
