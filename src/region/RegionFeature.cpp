#include "region/RegionFeature.h"
#include "city/StatusReader.h"
#include "core/Layout.h"
#include "core/Taskbar.h"
#include "core/Locale.h"
#include "region/RegionInterface.h"

#include "cIGZWin.h"
#include "cIGZWinMgr.h"
#include "imgui.h"

#include <Windows.h>
#include <algorithm>
#include <utility>

namespace
{
	constexpr uint64_t kAnswerMilliseconds = 250;
	constexpr uint64_t kReadMilliseconds = 1000;   // the cities change only in the game itself
}

Region::Feature::Feature(Ui& ui, cIGZImGuiService& service, const IconSet& icons, std::function<void()> askForWork, std::function<void()> toggleSettings)
	: ui_(ui), askForWork_(std::move(askForWork)), toggleSettings_(std::move(toggleSettings)), bar_(icons), panel_(icons), windows_(service, icons), style_(Locale::WindowsNumberStyle())
{
}

void Region::Feature::Render()
{
	// While a city loads the game draws, but does not give turns (BeforeDrawing): without an answer the windows are not there any more.
	const uint64_t now = GetTickCount64();
	if (!asked_) askedAt_ = now;
	isShown_ = isOpen_ && now - askedAt_ <= kAnswerMilliseconds;
	if (now - askedAt_ > kAnswerMilliseconds) return;
	const FontScope font(ui_);
	const float scale = ui_.Scale();
	if (isShown_ && isOriginal_)
	{
		if (bar_.DrawReturnButton(scale)) isOriginal_ = false;
	}
	else if (isShown_)
	{
		const ImVec2 screen = ImGui::GetIO().DisplaySize;
		const City::Places places = City::PlacesFor(Theme::layout, { screen.x, screen.y, scale, Taskbar::HeightBelow(ImGui::GetMainViewport()->PlatformHandle) }, City::Bar::ToolbarWidth(City::RegionToolbar(), scale), 0.0f, false);
		if (!city_) panel_.HideCity();
		else if (const uint32_t button = panel_.DrawCity(*city_, texts_, scale, places.top, Theme::layout.isBottomFree ? places.bottom : screen.y, windows_.IsDialogOpen())) clicked_ = { City::ActionKind::Region, button };
		if (const City::Click click = bar_.Draw(status_, marks_, texts_, scale, places); click.action.kind != City::ActionKind::None) clicked_ = click.action;
		windows_.RenderWindows(scale, places.top, places.windows.bottom);
		const bool isTransport = std::find(marks_.on.begin(), marks_.on.end(), City::RegionButton::kTransport) != marks_.on.end();
		if (isTransport) panel_.DrawLegend(texts_, scale, places.windows.bottom);
		windows_.RenderDialogs(scale);
	}
	if (asked_) return;
	asked_ = true;
	askForWork_();
}

void Region::Feature::Work()
{
	asked_ = false;
	cIGZWin* const region = Interface::Window();
	cIGZWinMgr* const manager = region ? region->GetWindowManager() : nullptr;
	isOpen_ = manager != nullptr;
	if (!manager) { Close(); return; }
	if (!hasTexts_) texts_ = City::LoadTexts();
	hasTexts_ = true;
	const City::Action action = std::exchange(clicked_, {});
	if (!manager->IsModal()) Do(*region, action);   // the original buttons do not work behind a dialog either
	if (isOriginal_)
	{
		windows_.Forget();
		if (!showsOriginal_) Interface::Show(*region);
		showsOriginal_ = true;
		return;
	}
	showsOriginal_ = false;
	Interface::Hide(*region);
	Read(*region);
	windows_.Work(*manager, *region, Interface::OwnWindows());
}

void Region::Feature::Read(cIGZWin& region)
{
	marks_ = Interface::ReadMarks(region);
	city_ = Interface::ReadCity(region, style_);
	const uint64_t now = GetTickCount64();
	if (now < nextRead_) return;
	nextRead_ = now + kReadMilliseconds;
	City::RegionData data;
	if (Interface::Read(data)) status_ = City::BuildStatus(data, style_);
}

void Region::Feature::Do(cIGZWin& region, const City::Action& action)
{
	switch (action.kind)
	{
	case City::ActionKind::Region: Interface::Press(region, action.id); break;
	case City::ActionKind::RegionSwitch: Interface::Switch(region, action.id); break;
	case City::ActionKind::Settings: toggleSettings_(); break;
	case City::ActionKind::Original: isOriginal_ = true; break;
	default: break;
	}
}

void Region::Feature::Close()
{
	windows_.Forget();
	bar_.Open(nullptr);
	city_.reset();
	clicked_ = {};
	nextRead_ = 0;
	asked_ = isOpen_ = isShown_ = isOriginal_ = showsOriginal_ = false;   // the original only for this visit, as in a city
}
