#include "city/CityFeature.h"
#include "city/StatusReader.h"
#include "core/Locale.h"
#include "core/Log.h"

#include <Windows.h>
#include <utility>

namespace
{
	constexpr uint64_t kRefreshMilliseconds = 250;   // days go by quickly at the highest speed
}

City::Feature::Feature(Ui& ui, std::function<void()> askForWork, std::function<void()> togglePopulation)
	: ui_(ui), askForWork_(std::move(askForWork)), togglePopulation_(std::move(togglePopulation)), style_(Locale::WindowsNumberStyle())
{
}

void City::Feature::SetCity(cISC4City* city)
{
	game_.Close();
	city_ = nullptr;
	nextRefresh_ = 0;
	ready_ = false;
	original_ = false;
	clicked_ = {};
	bar_.Open(nullptr);
	if (!city) return;
	if (!game_.Open())
	{
		Log::Write(Log::Level::Error, "City interface: the windows of the game were not found. The original interface stays.");
		return;
	}
	city_ = city;
	texts_ = LoadTexts();
}

void City::Feature::Render()
{
	if (!city_) return;
	Refresh(*city_);
	if (!ready_) return;
	const FontScope font(ui_);
	const float scale = ui_.Scale();
	if (original_)
	{
		if (bar_.DrawReturnButton(scale)) original_ = false;
		return;
	}
	const Click click = bar_.Draw(status_, texts_, scale);
	if (click.population) togglePopulation_();
	if (click.action.kind != ActionKind::None) clicked_ = click.action;
	bottomSpace_ = static_cast<int32_t>(Bar::Height(scale));
	AskForWork();
}

void City::Feature::AskForWork()
{
	if (asked_) return;
	asked_ = true;
	askForWork_();
}

void City::Feature::Work()
{
	asked_ = false;
	// A dialog opened by a click runs the game's loop inside it, and this is called again from there.
	if (working_ || !city_) return;
	const Action action = std::exchange(clicked_, {});
	if (game_.IsDialogOpen()) return;   // the original buttons do not work behind a dialog either
	working_ = true;
	if (action.kind == ActionKind::Original)
	{
		original_ = true;
		game_.ShowOriginal();
	}
	else
	{
		game_.Run(action);       // may close the city
		if (!original_) game_.KeepHidden(bottomSpace_);
	}
	clicked_ = {};   // what was clicked behind a dialog that this action opened
	working_ = false;
}

void City::Feature::Refresh(cISC4City& city)
{
	const uint64_t now = GetTickCount64();
	if (now < nextRefresh_) return;
	nextRefresh_ = now + kRefreshMilliseconds;
	StatusData data;
	if (!ReadStatus(city, data)) return;
	status_ = BuildStatus(data, style_);
	if (!ready_) Log::Write(Log::Level::Info, "City interface: first data read, city %s, funds %lld, rating %d.",
		data.founded ? "founded" : "not founded", static_cast<long long>(data.funds), data.mayorRating);
	ready_ = true;
}
