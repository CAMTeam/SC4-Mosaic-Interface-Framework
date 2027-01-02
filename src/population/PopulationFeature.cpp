#include "population/PopulationFeature.h"
#include "core/Locale.h"
#include "core/Log.h"

#include <Windows.h>

namespace
{
	constexpr uint64_t kRefreshMilliseconds = 1000;
}

Population::Feature::Feature(Ui& ui, bool startsOpen) : ui_(ui), panel_(startsOpen), style_(Locale::WindowsNumberStyle()) {}

void Population::Feature::SetCity(cISC4City* city)
{
	city_ = city;
	nextRefresh_ = 0;
	ready_ = false;
	if (city) texts_ = LoadTexts();
}

void Population::Feature::Render(const City::Places* places)
{
	if (!city_) return;
	Refresh(*city_);
	if (!ready_) return;
	const FontScope font(ui_);
	const float scale = ui_.Scale();
	const City::Column standard{ Theme::layout.population, Panel::StandardTop(scale), 0.0f };
	panel_.Draw(view_, texts_, scale, ownButton_, places ? places->population : standard, places ? places->top : 0.0f);
}

void Population::Feature::Refresh(cISC4City& city)
{
	const uint64_t now = GetTickCount64();
	if (now < nextRefresh_) return;
	nextRefresh_ = now + kRefreshMilliseconds;
	Data data;
	if (!ReadCity(city, data)) return;
	view_ = BuildView(data, style_);
	if (!ready_) Log::Write(Log::Level::Info, "Population panel: first data read, %d residents, age data %s.",
		data.population, view_.ages.empty() ? "missing" : "present");
	ready_ = true;
}
