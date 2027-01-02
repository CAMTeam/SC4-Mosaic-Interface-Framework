#include "city/CityFeature.h"
#include "city/StatusReader.h"
#include "core/Locale.h"
#include "core/Log.h"
#include "icons/IconReader.h"

#include "imgui.h"

#include <Windows.h>
#include <utility>

namespace
{
	constexpr uint64_t kRefreshMilliseconds = 250;   // days go by quickly at the highest speed
	constexpr float kBothWindows = 1612.0f;          // width for the widest window in the middle and the data views beside it
	constexpr float kGap = 6.0f;                     // between the toolbar and the windows over it, at scale 1

	City::Action ActionFor(const Catalogue::Panel::Choice& choice)
	{
		using City::ActionKind;
		switch (choice.use)
		{
		case Catalogue::Use::Network: return { ActionKind::Network, choice.id };
		case Catalogue::Use::Plant: return { ActionKind::Plant, choice.id };
		case Catalogue::Use::Terrain: return { ActionKind::Terrain, choice.id };
		case Catalogue::Use::Disaster: return { ActionKind::Disaster, choice.id };
		default: return { ActionKind::Place, choice.id };
		}
	}
}

City::Feature::Feature(Ui& ui, cIGZImGuiService& service, std::function<void()> askForWork, std::function<void()> togglePopulation)
	: ui_(ui), askForWork_(std::move(askForWork)), togglePopulation_(std::move(togglePopulation)), bar_(icons_),
	catalogue_(service), map_(service), dialogs_(service), style_(Locale::WindowsNumberStyle())
{
	IconReader::UseIconsOfTheme(icons_);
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
	catalogue_.SetCity(city);
	map_.SetCity(city);
	budget_.SetCity(city);
	statistics_.SetCity(city);
	dataViews_.Reset();
	dialogs_.Forget();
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
		dialogs_.Forget();
		if (bar_.DrawReturnButton(scale)) original_ = false;
		return;
	}
	const Click click = bar_.Draw(status_, texts_, scale, map_.Reserved(scale));
	if (click.population) togglePopulation_();
	if (click.action.kind != ActionKind::None) clicked_ = click.action;
	const ImVec2 screen = ImGui::GetIO().DisplaySize;
	const float barTop = screen.y - Bar::Height(scale);
	const float gap = kGap * scale;
	if (bar_.IsOpen()) CloseWindows();   // its menu is in the same place
	// In the corner, or over the toolbar when that reaches the corner.
	const bool cornerIsFree = bar_.ToolbarRight() <= screen.x - map_.Reserved(scale);
	map_.Render((cornerIsFree ? screen.y - Bar::StatusHeight(scale) : barTop) - gap, scale);
	// Not during a dialog: nothing in them works then, and a click would bring them over it.
	dialogs_.RenderWindows(scale, barTop - gap);
	if (!dialogs_.IsDialogOpen())
	{
		budget_.Render(texts_, style_, map_.Reserved(scale), barTop - gap, scale);
		statistics_.Render(texts_, style_, map_.Reserved(scale), barTop - gap, scale);
		// Over the small map, which is as wide as it is high. On a narrow screen another window takes its place for a while.
		const bool isCovered = screen.x < kBothWindows * scale && (budget_.IsOpen() || statistics_.IsOpen() || catalogue_.IsOpen());
		if (!isCovered) dataViews_.Render(texts_, barTop - map_.Reserved(scale) - gap, scale);
	}
	if (dialogs_.IsDialogOpen()) dialogs_.RenderDialogs(scale);
	else if (const auto choice = catalogue_.Render(texts_, icons_, style_, map_.Reserved(scale), barTop - gap, scale)) clicked_ = ActionFor(*choice);
	bottomSpace_ = static_cast<int32_t>(Bar::Height(scale));
	AskForWork();
}

void City::Feature::CloseWindows()
{
	catalogue_.Close();
	budget_.Close();
	statistics_.Close();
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
	// Also inside the loop of a dialog that one of the clicks below opened.
	if (cIGZWinMgr* const windows = city_ && !original_ ? game_.Windows() : nullptr) dialogs_.Work(*windows, *game_.Window());
	// A dialog opened by a click runs the game's loop inside it, and this is called again from there.
	if (working_ || !city_) return;
	const Action action = std::exchange(clicked_, {});
	if (game_.IsDialogOpen())   // the original buttons do not work behind a dialog either
	{
		budget_.Forget();
		return;
	}
	working_ = true;
	Do(action);       // may close the city
	if (city_ && !original_)
	{
		if (const auto button = game_.TakeBudgetLink())
			if (const auto target = Budget::TargetOf(*button)) { CloseWindows(); bar_.Open(nullptr); budget_.Show(*target); }
		game_.KeepHidden(bottomSpace_);
		catalogue_.Work(*city_, game_.IsEverythingUnlocked());
		map_.Work(*city_, *game_.View());
		budget_.Work(*city_);
		statistics_.Work(*city_);
		dataViews_.Work(game_);
	}
	clicked_ = {};   // what was clicked behind a dialog that this action opened
	budget_.Forget();
	working_ = false;
}

void City::Feature::Do(const Action& action)
{
	switch (action.kind)
	{
	case ActionKind::Original:
		original_ = true;
		dataViews_.Reset();
		game_.ShowOriginal();
		break;
	case ActionKind::Catalogue:
		budget_.Close();
		statistics_.Close();
		catalogue_.Toggle(static_cast<Catalogue::Category>(action.id));
		break;
	case ActionKind::Budget:
		catalogue_.Close();
		statistics_.Close();
		game_.CloseOpenPanel();   // the original window of the budget could be open
		budget_.Toggle();
		break;
	case ActionKind::Graphs:
	case ActionKind::Polls:
		catalogue_.Close();
		budget_.Close();
		game_.CloseOpenPanel();
		if (action.kind == ActionKind::Graphs) statistics_.ToggleGraphs();
		else statistics_.TogglePolls();
		break;
	case ActionKind::DataViews:
		dataViews_.Toggle();
		break;
	case ActionKind::MySims:
		CloseWindows();
		game_.ToggleMySims();
		break;
	case ActionKind::Map:
		map_.Toggle();
		break;
	case ActionKind::Place:
		if (catalogue_.MayUse(*city_, Catalogue::Use::Building, action.id, game_.IsEverythingUnlocked())) game_.Run(action);
		break;
	case ActionKind::Button:
	case ActionKind::Panel:
	case ActionKind::News:
		CloseWindows();   // they would cover the window of the game
		game_.Run(action);
		break;
	default:
		game_.Run(action);
		break;
	}
}

void City::Feature::ReleaseTextures()
{
	catalogue_.Clear();
	map_.Clear();
	dialogs_.Clear();
}

void City::Feature::Refresh(cISC4City& city)
{
	const uint64_t now = GetTickCount64();
	if (now < nextRefresh_) return;
	nextRefresh_ = now + kRefreshMilliseconds;
	StatusData data;
	if (!ReadStatus(city, data)) return;
	// Founding a city changes its tools: the terrain tools of a new city are not for a founded one.
	if (ready_ && data.founded != status_.founded) catalogue_.Close();
	status_ = BuildStatus(data, style_);
	if (!ready_) Log::Write(Log::Level::Info, "City interface: first data read, city %s, funds %lld, rating %d.",
		data.founded ? "founded" : "not founded", static_cast<long long>(data.funds), data.mayorRating);
	ready_ = true;
}
