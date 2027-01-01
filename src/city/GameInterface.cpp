// Sources, SimCity 4.exe 1.1.641 (disasm) and the UI scripts of SimCity_1.dat:
//  * cISC4View3DWin::MinimizeUI (slot 55 of vtable 0x00ABCE40, 0x007E91E0) is the game's own "Hide Toolbars": it hides the
//    control panel, the panel of the current mode and the news, closes the open menu and shows a small button.
//  * The windows below are children of the view window (0x007EDED0 to 0x007EE5E0).
//  * A click on any of their buttons arrives as a command message with 0x287259F6 and the button's id. The view is a
//    message filter of these windows (0x007F58E0); it passes the click to 0x007F4690. cGZWin::DoMessage (0x0099CCF0) asks
//    the filters whether the window is visible or not.
//  * Commands: the game's buttons call ExecuteCommand(id, nullptr, nullptr) too, for example at 0x007F4DA3.
// Confidence: probable. Not yet tested in game.

#include "city/GameInterface.h"
#include "core/Log.h"

#include "cGZMessage.h"
#include "cIGZCommandServer.h"
#include "cIGZWin.h"
#include "cIGZWinBtn.h"
#include "cISC4App.h"
#include "cISC4View3DWin.h"
#include "GZServPtrs.h"

namespace
{
	constexpr uint32_t kAppWindow = 0x6104489A;
	constexpr uint32_t kViewWindow = 0x9A47B417;
	constexpr uint32_t kWindowInterface = 0x22BA0121;   // compared by cGZWin::EnumChildren, 0x0099D743
	constexpr uint32_t kButtonActivated = cIGZWinBtn::tBtnWinProcCommands::Activated;

	constexpr uint32_t kControlPanel = 0x0987B48F;      // zoom, speed, modes and the small map
	constexpr uint32_t kHiddenWindows[] = {
		0x00000043,   // the button that MinimizeUI shows
		0x69E40A1F,   // mayor toolbar
		0xE9889775,   // dashboard: funds, rating, RCI
		0xC991EDA8,   // god toolbar of a new city
		0x0A78827A,   // god toolbar of a founded city
		0xC98F49F1,   // options
	};

	// Moves one child of the view window up, out of the space of the bars.
	bool LiftAbove(cIGZWin* view, uint32_t, void* child, void* context)
	{
		cIGZWin* const window = static_cast<cIGZWin*>(child);
		const int32_t limit = view->GetH() - *static_cast<const int32_t*>(context);
		const bool fits = window->GetH() <= limit;
		if (fits && window->IsVisible() && window->GetB() > limit) window->GZWinOffset(0, limit - window->GetB());
		return true;
	}
}

bool City::GameInterface::Open()
{
	Close();
	const cISC4AppPtr app;
	cIGZWin* const main = app ? app->GetMainWindow() : nullptr;
	cIGZWin* const parent = main ? main->GetChildWindowFromID(kAppWindow) : nullptr;
	if (!parent || !parent->GetChildAs(kViewWindow, kGZIID_cISC4View3DWin, reinterpret_cast<void**>(&view_)) || !view_) return false;
	view_->Release();
	window_ = view_->AsIGZWin();
	return window_ != nullptr;
}

void City::GameInterface::Close()
{
	window_ = nullptr;
	view_ = nullptr;
}

void City::GameInterface::ShowOriginal()
{
	if (view_) view_->MinimizeUI(false);
}

void City::GameInterface::KeepHidden(int32_t bottomSpace)
{
	if (!window_) return;
	const cIGZWin* const panel = window_->GetChildWindowFromID(kControlPanel);
	if (panel && panel->IsVisible()) view_->MinimizeUI(true);
	for (const uint32_t id : kHiddenWindows)
	{
		cIGZWin* const window = window_->GetChildWindowFromID(id);
		if (window && window->IsVisible()) window->HideWindow();
	}
	window_->EnumChildren(kWindowInterface, &LiftAbove, &bottomSpace);
}

void City::GameInterface::Run(const Action& action)
{
	if (!window_) return;
	if (action.kind == ActionKind::Command)
	{
		const cIGZCommandServerPtr commands;
		if (commands) commands->ExecuteCommand(action.id, nullptr, nullptr);
	}
	else if (action.kind == ActionKind::Button)
	{
		cIGZWin* const panel = window_->GetChildWindowFromID(kControlPanel);
		if (!panel) return;
		cGZMessage message(cIGZWin::tWinProcMessageTypes::Command);
		message.dwData1 = kButtonActivated;
		message.dwData2 = action.id;
		panel->DoMessage(message);
	}
}
