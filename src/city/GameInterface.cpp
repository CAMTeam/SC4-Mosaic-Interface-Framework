// Sources, SimCity 4.exe 1.1.641 (disasm) and the UI scripts of SimCity_1.dat:
//  * cISC4View3DWin::MinimizeUI (slot 55 of vtable 0x00ABCE40, 0x007E91E0) is the game's own "Hide Toolbars": it hides the
//    control panel, the toolbar of the current mode, its panels and the news, closes the open menu and shows a small button.
//  * The windows below are children of the view window (0x007EDED0 to 0x007EE5E0).
//  * A click on any of their buttons arrives as a command message with 0x287259F6 and the button's id. The view is a
//    message filter of these windows (0x007F58E0); it passes the click to 0x007F4690. cGZWin::DoMessage (0x0099CCF0) asks
//    the filters whether the window is visible or not.
//  * Commands: the game's buttons call ExecuteCommand(id, nullptr, nullptr) too, for example at 0x007F4DA3.
// Confidence: probable. The tools of networks and plants are not yet tested in game.

#include "city/GameInterface.h"
#include "city/BudgetLinks.h"
#include "city/Places.h"
#include "core/Log.h"
#include "dialogs/DialogReader.h"

#include "cGZMessage.h"
#include "cIGZCommandParameterSet.h"
#include "cIGZCommandServer.h"
#include "cIGZWin.h"
#include "cIGZWinBtn.h"
#include "cIGZWinMgr.h"
#include "cISC4App.h"
#include "cISC4View3DWin.h"
#include "cISC4ViewManager.h"
#include "cRZAutoRefCount.h"
#include "cRZBaseVariant.h"
#include "GZServPtrs.h"

#include <algorithm>
#include <utility>
#include <iterator>
namespace
{
	void SendClick(cIGZWin& window, uint32_t button)
	{
		cGZMessage message(cIGZWin::tWinProcMessageTypes::Command);
		message.dwData1 = cIGZWinBtn::tBtnWinProcCommands::Activated;
		message.dwData2 = button;
		window.DoMessage(message);
	}

	// Once for each start of the game: it is asked for in every frame.
	void LogNoPicture(const char* reason)
	{
		static bool isLogged = false;
		if (!std::exchange(isLogged, true)) Log::Write(Log::Level::Warning, "Small map: no picture of the data view, %s.", reason);
	}

	// The object of the news belongs to the one of the view. Does nothing when there is none.
	void CallNews(cISC4View3DWin& view, std::size_t offset, std::size_t slot)
	{
		void* const news = *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(&view) + offset);
		if (!news) return;
		using Function = void(__thiscall*)(void*);
		(*reinterpret_cast<Function**>(news))[slot](news);
	}

	constexpr uint32_t kAppWindow = 0x6104489A;
	constexpr uint32_t kViewWindow = 0x9A47B417;
	constexpr uint32_t kWindowInterface = 0x22BA0121;   // compared by cGZWin::EnumChildren, 0x0099D743

	constexpr uint32_t kControlPanel = 0x0987B48F;      // zoom, speed, modes and the small map
	constexpr uint32_t kRestoreButton = 0x00000043;     // shown by MinimizeUI
	constexpr uint32_t kMayorToolbar = 0x69E40A1F;
	constexpr uint32_t kToolbars[] = {
		kMayorToolbar,
		0xE9889775,   // dashboard: funds, rating, RCI
		0xC991EDA8,   // god toolbar of a new city
		0x0A78827A,   // god toolbar of a founded city
		0xC98F49F1,   // options
	};
	// The toolbar of the mode with the sims, its parts and the profile of one sim (UI script 0xAA1F1F57, 0x0076E8E0).
	constexpr uint32_t kMySims[] = { 0x698894D3, 0xCA1F1D9C, 0xEA1F1E4D, 0xAA1F1EC5, 0xEA1F1E5E, 0x6A61E29F };
	constexpr uint32_t kToggleMySims = 0x6A935CA8;      // command, see Tools.cpp
	constexpr uint32_t kNewsStrip = 0xCA2AEDC0;
	constexpr std::size_t kNewsOffset = 0x2DC;          // the object of the news in the one of the view (0x007E92C0)
	constexpr std::size_t kShowNewsSlot = 5, kHideNewsSlot = 6;   // of its vtable 0x00AB5164
	constexpr uint32_t kOpenNews = 0xCA2AEDCC;          // button of the strip
	constexpr uint32_t kNewsWindow = 0xAA231508;
	// The message of a click in a menu of items, and the kinds of them. Its handler, 0x007F3E9A, calls 0x007E9FA0, which
	// starts the tool. The game's own scripts send it to the view too (tool_plop_network, 0x0040C720).
	constexpr uint32_t kMenuItemClicked = 0x49D993D4;
	constexpr uint32_t kNetworkItem = 0x4A2B2467, kPlantItem = 0xEA5AD08D, kTerrainItem = 0x4A2B2462, kDisasterItem = 0x4A2B2464;
	constexpr uint32_t kPlaceLotTool = 0xEC3E82F8;      // command; its parameter is the lot (0x007F31F0)

	// Set by the cheat (0x007F3567) and read by the building menus (0x007F04A0), in the object of the view.
	constexpr std::size_t kEverythingUnlockedOffset = 0x446;

	// Where SetBaseView (0x007A6270) keeps the data view, in the object of the view manager.
	constexpr std::size_t kBaseViewOffset = 0x9D4;

	constexpr uint32_t kToggleMayorPanel = 0x6A935CA4;  // command, see Tools.cpp

	// The windows that the dashboard opens.
	constexpr uint32_t kPanels[] = {
		0x6A15C767, 0xAA15EF06, 0x2A1D96B1,               // advisors
		0xCA4C332D, 0xAA3AC000, 0xAA3AC001, 0xAA3AC002,   // budget
		0x8A8B5B71, 0x8A8B5B72, 0x0A4A8176,               // graphs
		0x6A64E3C0,                                       // polls
		0xABC619D2,                                       // building styles
	};
	// The windows of the data views are inside one that is always visible. This one in it does the work: it has no picture of
	// its own, counts as visible while the data views are open (0x0079DE40), and is the view manager (0x007E60B0).
	constexpr uint32_t kDataViews = 0xAA32BCE6;
	constexpr uint32_t kDataViewWindow = 0x00004200;
	constexpr uint32_t kDataViewMap = 0x00004203;       // the map that it fills (0x007A2FF4), in 0x8A2871C3
	constexpr uint32_t kSmallMapInterface = 0xCA318385;  // of every map (0x007A6654)
	constexpr uintptr_t kSmallMapTable = 0x00AB838C;     // vtable of the interface (0x007A8945)
	constexpr std::size_t kSmallMapPictureOffset = 0x1C; // the picture over the city (0x007A7080)
	constexpr uint32_t kExpandDataViews = 0xEA8B80A6;   // button that opens the part with the map (0x007A5F3C)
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
	if (window_) BudgetLinks::Listen(*view_);
	return window_ != nullptr;
}

void City::GameInterface::Close()
{
	BudgetLinks::Take(false);
	window_ = nullptr;
	view_ = nullptr;
	lifted_.clear();
	openPanel_ = 0;
	wantsDataViewMap_ = false;
}

bool City::GameInterface::IsDialogOpen() const
{
	cIGZWinMgr* const manager = Windows();
	return manager && manager->IsModal();
}

cIGZWinMgr* City::GameInterface::Windows() const { return window_ ? window_->GetWindowManager() : nullptr; }

void City::GameInterface::ShowOriginal()
{
	if (!window_) return;
	BudgetLinks::Take(false);
	PutBack();
	ShowDataView(0);
	wantsDataViewMap_ = false;
	view_->MinimizeUI(true);   // the game must think that everything is hidden, or it does not show what KeepHidden hid
	if (cIGZWin* const dataViews = window_->GetChildWindowFromID(kDataViews)) dataViews->ShowWindow();
	view_->MinimizeUI(false);
}

void City::GameInterface::KeepHidden(const BarSpace& space, bool hasNews)
{
	if (!window_) return;
	BudgetLinks::Take(true);
	// MinimizeUI would also close the toolbar of the sims, so what comes with it is hidden one by one.
	const bool isInMySims = IsInMySims();
	if (isInMySims)
	{
		if (IsOnScreen(kControlPanel)) window_->GetChildWindowFromID(kControlPanel)->HideWindow();
		for (const uint32_t id : kToolbars) if (IsOnScreen(id)) window_->GetChildWindowFromID(id)->HideWindow();
	}
	else if (IsOnScreen(kControlPanel)) HideEverything();
	// A change of mode, such as founding the city, shows its toolbar, the news and the polls while the rest stays hidden.
	// MinimizeUI hides them only after everything was shown.
	for (const uint32_t id : kToolbars)
	{
		if (isInMySims || !IsOnScreen(id)) continue;
		view_->MinimizeUI(false);
		HideEverything();
		break;
	}
	// The game closed it, for example to open the advisors.
	if (wantsDataViewMap_ && !IsDataViewMapShown()) wantsDataViewMap_ = false;
	// MOSAIC has its own list of data views. Hiding the outer window leaves the one that does the work as it is.
	if (!wantsDataViewMap_ && IsOnScreen(kDataViews)) window_->GetChildWindowFromID(kDataViews)->HideWindow();
	if (space_ != space) PutBack();   // another theme or size of the screen: from the places of the game to the new ones
	space_ = space;
	if (hasNews) MoveHeadlines();
	else HideHeadlines();
	window_->EnumChildren(kWindowInterface, &MoveOutOfBars, this);
}

void City::GameInterface::HideEverything()
{
	view_->MinimizeUI(true);
	openPanel_ = 0;
	if (cIGZWin* const button = window_->GetChildWindowFromID(kRestoreButton)) button->HideWindow();
	// MinimizeUI knows only the toolbar of the mode it thinks is open.
	for (const uint32_t id : kToolbars) if (IsOnScreen(id)) window_->GetChildWindowFromID(id)->HideWindow();
}

// As the game does for the modes without news (0x007E8C73).
void City::GameInterface::HideHeadlines()
{
	// It needs both windows (0x00772A24).
	if (IsOnScreen(kNewsStrip) && window_->GetChildWindowFromID(kNewsWindow)) CallNews(*view_, kNewsOffset, kHideNewsSlot);
}

// The strip with the headlines goes to the edge without the toolbar of MOSAIC, which would be over it.
void City::GameInterface::MoveHeadlines()
{
	cIGZWin* const strip = window_->GetChildWindowFromID(kNewsStrip);
	if (!strip) return;
	// As MinimizeUI(false) does (0x007E92C0): this also starts the clock that changes the headlines (0x00772920).
	if (!strip->IsVisible()) CallNews(*view_, kNewsOffset, kShowNewsSlot);
	const int32_t top = space_.isToolbarAtTop ? window_->GetH() - space_.bottom - strip->GetH() : space_.top;
	const int32_t from = strip->GetT();
	if (from == top) return;
	strip->GZWinOffset(0, top - from);
	std::erase_if(lifted_, [](const Lifted& lifted) { return lifted.id == kNewsStrip; });
	lifted_.push_back({ strip, kNewsStrip, from - top, top });
}

bool City::GameInterface::IsInMySims() const
{
	return std::any_of(std::begin(kMySims), std::end(kMySims), [this](uint32_t id) { return IsOnScreen(id); });
}

// As the buttons of the modes in the original control panel. Leaving goes to the mode of the mayor, the one of MOSAIC.
void City::GameInterface::ToggleMySims()
{
	if (window_) Run({ ActionKind::Command, IsInMySims() ? kToggleMayorPanel : kToggleMySims });
}

// Moves one child of the view window out of the space of the bars.
bool City::GameInterface::MoveOutOfBars(cIGZWin* view, uint32_t id, void* child, void* context)
{
	GameInterface& self = *static_cast<GameInterface*>(context);
	cIGZWin* const window = static_cast<cIGZWin*>(child);
	if (!window->IsVisible()) return true;
	const Span whole{ window->GetT(), window->GetB() };
	Span seen = whole;
	// What follows the mouse is not held back at the top.
	const bool takesMouse = !window->GetFlag(cIGZWin::WinFlag_IgnoreMouse) && !window->GetFlag(cIGZWin::WinFlag_MouseTrans);
	const int32_t top = takesMouse ? self.space_.top : 0, bottom = view->GetH() - self.space_.bottom;
	if (top > 0 && whole.top < top)
	{
		const Dialogs::Area part = Dialogs::SeenPart(*window);
		int32_t left = 0, corner = 0;
		Dialogs::Corner(*window, left, corner);   // on the screen, as the part
		seen = { whole.top + part.top - corner, whole.top + part.bottom - corner };
	}
	const int32_t distance = -WayOutOfBars(whole, seen, top, bottom);
	if (distance == 0) return true;
	window->GZWinOffset(0, -distance);
	for (Lifted& lifted : self.lifted_)
	{
		if (lifted.id != id) continue;
		lifted.distance = lifted.window == window ? lifted.distance + distance : distance;   // a menu is a new window every time
		lifted.window = window;
		lifted.top = window->GetT();
		return true;
	}
	self.lifted_.push_back({ window, id, distance, window->GetT() });
	return true;
}

void City::GameInterface::PutBack()
{
	for (const Lifted& lifted : lifted_)
	{
		cIGZWin* const window = window_->GetChildWindowFromID(lifted.id);
		// Not when the game has given it another place since.
		if (window && window == lifted.window && window->GetT() == lifted.top) window->GZWinOffset(0, lifted.distance);
	}
	lifted_.clear();
}

bool City::GameInterface::IsOnScreen(uint32_t id) const
{
	const cIGZWin* const window = window_->GetChildWindowFromID(id);
	return window && window->IsVisible();
}

bool City::GameInterface::IsPanelOpen() const
{
	for (const uint32_t id : kPanels) if (IsOnScreen(id)) return true;
	return false;
}

cIGZWin* City::GameInterface::DataViewWindow() const
{
	cIGZWin* const dataViews = window_ ? window_->GetChildWindowFromID(kDataViews) : nullptr;
	return dataViews ? dataViews->GetChildWindowFromIDRecursive(kDataViewWindow) : nullptr;
}

uint32_t City::GameInterface::ShownDataView() const
{
	const cIGZWin* const window = DataViewWindow();
	if (!window || !window->IsVisible()) return 0;
	const cISC4ViewManager* const manager = view_->GetViewManager();
	return manager ? *reinterpret_cast<const uint32_t*>(reinterpret_cast<const uint8_t*>(manager) + kBaseViewOffset) : 0;
}

cIGZBuffer* City::GameInterface::DataViewPicture() const
{
	if (ShownDataView() == 0) return nullptr;
	// The map is not in the window that does the work, but in another one beside it, which is hidden until the map is opened.
	cIGZWin* const dataViews = window_->GetChildWindowFromID(kDataViews);
	cIGZWin* const map = dataViews ? dataViews->GetChildWindowFromIDRecursive(kDataViewMap) : nullptr;
	cIGZUnknown* small = nullptr;
	if (!map || !map->QueryInterface(kSmallMapInterface, reinterpret_cast<void**>(&small)) || !small)
	{
		LogNoPicture("the game has no map for it");
		return nullptr;
	}
	const bool isKnown = *reinterpret_cast<const uintptr_t*>(small) == kSmallMapTable;
	cIGZBuffer* const picture = isKnown ? *reinterpret_cast<cIGZBuffer* const*>(reinterpret_cast<const uint8_t*>(small) + kSmallMapPictureOffset) : nullptr;
	if (!picture) LogNoPicture(isKnown ? "the map has none yet" : "the map is of another class");
	map->Release();   // the interface is a part of the window, which QueryInterface has counted (0x007A6650)
	return picture;
}

void City::GameInterface::ShowDataViewMap(bool show)
{
	cIGZWin* const window = DataViewWindow();
	cIGZWin* const around = window_ ? window_->GetChildWindowFromID(kDataViews) : nullptr;
	if (!window || !around) return;
	wantsDataViewMap_ = show;
	if (!show) { around->HideWindow(); return; }
	if (!window->IsVisible()) window->ShowWindow();
	SendClick(*window, kExpandDataViews);
	around->ShowWindow();
}

bool City::GameInterface::IsDataViewMapShown() const
{
	const cIGZWin* const window = DataViewWindow();
	return wantsDataViewMap_ && window && window->IsVisible();
}

// As the button of the dashboard (0x007E6FF2) and a button of the window (0x007A0F30). While the window is closed the game
// shows no data view but those that a tool brings with it (0x007A5610).
void City::GameInterface::ShowDataView(uint32_t mode)
{
	cIGZWin* const window = DataViewWindow();
	cISC4ViewManager* const manager = window ? view_->GetViewManager() : nullptr;
	if (!manager) return;
	if (mode == 0)
	{
		wantsDataViewMap_ = false;   // its window closes with the data view
		if (!window->IsVisible()) return;
		manager->SetBaseView(0);
		window->HideWindow();
		return;
	}
	if (!window->IsVisible()) window->ShowWindow();
	manager->SetBaseView(mode);
}

// The game has no command for this: its dashboard only changes from one panel to another. It closes them all when the
// interface is minimized in the mayor mode (0x007E8CA0). Hiding the windows here instead would leave the game thinking that
// they are open.
void City::GameInterface::ClosePanels()
{
	view_->MinimizeUI(false);
	// A city can start with no mode. If the game changes the mode only later, KeepHidden does the rest then.
	if (!IsOnScreen(kMayorToolbar)) Run({ ActionKind::Command, kToggleMayorPanel });
	HideEverything();
}

std::optional<uint32_t> City::GameInterface::TakeBudgetLink()
{
	const std::optional<uint32_t> button = window_ ? BudgetLinks::Last() : std::nullopt;
	// The view has closed the other panels and thinks that the budget is open (0x007E7A36).
	if (button) ClosePanels();
	return button;
}

void City::GameInterface::CloseOpenPanel()
{
	if (window_ && IsPanelOpen()) ClosePanels();
}

void City::GameInterface::Run(const Action& action)
{
	if (!window_) return;
	switch (action.kind)
	{
	case ActionKind::Command:
	{
		const cIGZCommandServerPtr commands;
		if (commands) commands->ExecuteCommand(action.id, nullptr, nullptr);
		break;
	}
	case ActionKind::Panel:
		if (openPanel_ == action.id && IsPanelOpen()) { ClosePanels(); break; }
		Click(action.id);
		openPanel_ = action.id;
		break;
	case ActionKind::Button:
		Click(action.id);
		break;
	case ActionKind::Place:
		PlaceLot(action.id);
		break;
	case ActionKind::Network:
		UseMenuItem(kNetworkItem, action.id);
		break;
	case ActionKind::Plant:
		UseMenuItem(kPlantItem, action.id);
		break;
	case ActionKind::Terrain:
		UseMenuItem(kTerrainItem, action.id);
		break;
	case ActionKind::Disaster:
		UseMenuItem(kDisasterItem, action.id);
		break;
	case ActionKind::Direct:
		ClickWithoutMenu(action.id);
		break;
	case ActionKind::News:
		ToggleNews();
		break;
	case ActionKind::None:
	case ActionKind::Original:
	case ActionKind::Budget:
	case ActionKind::Graphs:
	case ActionKind::Polls:
	case ActionKind::DataViews:
	case ActionKind::MySims:
	case ActionKind::Catalogue:
	case ActionKind::Map:
	case ActionKind::Settings:
	case ActionKind::Region:
	case ActionKind::RegionSwitch:
		break;
	}
}

void City::GameInterface::Click(uint32_t button)
{
	// The message must go to the toolbar that has the button: for some buttons the game looks it up there without checking
	// that it was found (0x007E73AF).
	for (const uint32_t id : kToolbars)
	{
		cIGZWin* const toolbar = window_->GetChildWindowFromID(id);
		if (!toolbar || !toolbar->GetChildWindowFromID(button)) continue;
		SendClick(*toolbar, button);
		return;
	}
	Log::Write(Log::Level::Warning, "City interface: the game has no button 0x%08X now.", button);
}

// As if the menu with the button was open. These buttons do not look at the window that the message comes from, so any
// toolbar of the game can send it (0x007ED720, 0x007E7130).
void City::GameInterface::ClickWithoutMenu(uint32_t button)
{
	view_->CloseSecondaryMenu();
	for (const uint32_t id : kToolbars)
	{
		cIGZWin* const toolbar = window_->GetChildWindowFromID(id);
		if (!toolbar) continue;
		SendClick(*toolbar, button);
		return;
	}
}

bool City::GameInterface::IsEverythingUnlocked() const
{
	return view_ && reinterpret_cast<const uint8_t*>(view_)[kEverythingUnlockedOffset] != 0;
}

void City::GameInterface::PlaceLot(uint32_t lot)
{
	const cIGZCommandServerPtr commands;
	cRZAutoRefCount<cIGZCommandParameterSet> parameters;
	if (!commands || !commands->CreateCommandParameterSet(parameters.AsPPObj()) || !parameters) return;
	parameters->AppendParameter(cRZBaseVariant(lot));
	view_->CloseSecondaryMenu();
	commands->ExecuteCommand(kPlaceLotTool, parameters, nullptr);
}

// The strip with the headlines opens and closes the window of the news (0x00772810). It counts the clicks itself, so after
// something else closed the window the first click does nothing.
void City::GameInterface::ToggleNews()
{
	cIGZWin* const strip = window_->GetChildWindowFromID(kNewsStrip);
	if (!strip || !window_->GetChildWindowFromID(kNewsWindow)) return;   // the game does not check the second one
	const bool before = IsOnScreen(kNewsWindow);
	SendClick(*strip, kOpenNews);
	if (IsOnScreen(kNewsWindow) == before) SendClick(*strip, kOpenNews);
}

void City::GameInterface::UseMenuItem(uint32_t kind, uint32_t id)
{
	cGZMessage message(cIGZWin::tWinProcMessageTypes::Command);
	message.dwData1 = kMenuItemClicked;
	message.dwData2 = kind;
	message.dwData3 = id;
	window_->DoMessage(message);
}
