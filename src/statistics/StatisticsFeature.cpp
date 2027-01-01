#include "statistics/StatisticsFeature.h"

namespace
{
	// The game brings its own window up to date once a month (0x0076CC80).
	constexpr uint32_t kDaysBetweenReads = 30;
}

void Statistics::Feature::SetCity(cISC4City*)
{
	panel_.Close();
	data_ = {};
	isLoaded_ = false;
	wantsGraph_ = false;
	lastGraph_ = kNoGraph;
	readDay_ = 0;
}

bool Statistics::Feature::ShowsPolls() const { return panel_.Page() == Panel::kPollsPage && !wantsGraph_; }

void Statistics::Feature::TogglePolls()
{
	if (panel_.IsOpen() && ShowsPolls()) { panel_.Close(); return; }
	wantsGraph_ = false;
	panel_.Show(Panel::kPollsPage);
}

void Statistics::Feature::ToggleGraphs()
{
	if (panel_.IsOpen() && !ShowsPolls()) { panel_.Close(); return; }
	wantsGraph_ = !isLoaded_;
	if (isLoaded_) panel_.Show(lastGraph_ != kNoGraph ? lastGraph_ : FirstGraph());
	else panel_.Show(Panel::kPollsPage);
}

void Statistics::Feature::Render(const City::Texts& texts, Population::NumberStyle style, float reserved, float bottom, float scale)
{
	if (!isLoaded_) return;
	panel_.Draw(data_, texts, style, reserved, bottom, scale);
	if (panel_.Page() != Panel::kPollsPage) lastGraph_ = panel_.Page();
}

void Statistics::Feature::Work(cISC4City& city)
{
	if (!panel_.IsOpen()) { readDay_ = 0; return; }
	if (!isLoaded_)
	{
		reader_.Load(data_);
		isLoaded_ = true;
		if (wantsGraph_) panel_.Show(FirstGraph());
		wantsGraph_ = false;
	}
	const uint32_t today = Today(city);
	const bool isSame = panel_.Page() == readPage_ && panel_.Period() == readPeriod_;
	if (readDay_ != 0 && isSame && today - readDay_ < kDaysBetweenReads) return;
	readDay_ = today;
	readPage_ = panel_.Page();
	readPeriod_ = panel_.Period();
	if (readPage_ == Panel::kPollsPage) reader_.ReadPolls(city, data_);
	else reader_.ReadGraph(city, readPage_, readPeriod_, data_);
}
