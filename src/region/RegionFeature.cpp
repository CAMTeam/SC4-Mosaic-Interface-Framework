// Sources, SimCity 4.exe 1.1.641 (disasm): the window of the region view has the ID 0xEA659793 (0x007B192E) and is a child of
// the one of the game, 0x6104489A (0x004E10B3). Its toolbars, menus and the window of a city (0x0A551C50) are its children.

#include "region/RegionFeature.h"

#include "cIGZWin.h"
#include "cIGZWinMgr.h"
#include "cISC4App.h"
#include "GZServPtrs.h"
#include "imgui.h"

#include <Windows.h>
#include <utility>

namespace
{
	constexpr uint64_t kAnswerMilliseconds = 250;
	constexpr uint32_t kGameWindow = 0x6104489A, kRegionWindow = 0xEA659793;

	// Null while the game shows something else, such as the picture of a city that loads.
	cIGZWin* RegionWindow()
	{
		const cISC4AppPtr app;
		cIGZWin* const main = app ? app->GetMainWindow() : nullptr;
		cIGZWin* const game = main ? main->GetChildWindowFromID(kGameWindow) : nullptr;
		cIGZWin* const region = game ? game->GetChildWindowFromID(kRegionWindow) : nullptr;
		return region && region->IsVisible() ? region : nullptr;
	}
}

Region::Feature::Feature(Ui& ui, cIGZImGuiService& service, std::function<void()> askForWork)
	: ui_(ui), askForWork_(std::move(askForWork)), windows_(service)
{
}

void Region::Feature::Render()
{
	// While a city loads the game draws, but does not handle messages: without an answer the windows are not there any more.
	const uint64_t now = GetTickCount64();
	if (!asked_) askedAt_ = now;
	isShown_ = isOpen_ && now - askedAt_ <= kAnswerMilliseconds;
	if (now - askedAt_ > kAnswerMilliseconds) return;
	const FontScope font(ui_);
	const float scale = ui_.Scale();
	windows_.RenderWindows(scale, 0.0f, ImGui::GetIO().DisplaySize.y);
	windows_.RenderDialogs(scale);
	if (asked_) return;
	asked_ = true;
	askForWork_();
}

void Region::Feature::Work()
{
	asked_ = false;
	cIGZWin* const region = RegionWindow();
	cIGZWinMgr* const manager = region ? region->GetWindowManager() : nullptr;
	isOpen_ = manager != nullptr;
	if (manager) windows_.Work(*manager, *region);
	else windows_.Forget();
}

void Region::Feature::Close()
{
	windows_.Forget();
	asked_ = isOpen_ = isShown_ = false;
}
