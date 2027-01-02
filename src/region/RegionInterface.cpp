// Sources, SimCity 4.exe 1.1.641 (disasm) and the UI scripts 0xAA920991, 0xABC0ED33, 0xCA539340 and 0x0A8CD184 of SimCity_1.dat:
//  * The window of the region view has the ID 0xEA659793 (0x007B192E) and is a child of the one of the game, 0x6104489A
//    (0x004E10B3). Its toolbars, menus and the legend are its children (0x007B0470). Its vtable is 0x00AB9260.
//  * A click on any of their buttons arrives at it as a command message with 0x287259F6 and the button's id (0x007AFAA0).
//    That of the boundaries comes with 0x287259F7, and it reads the button, like that of the names.
//  * The map of the region is the object at +0xE0. Its chosen place is at +0xE4 (0x0074C6E0), with the position of the city in
//    the region at +0x08 and +0x0C (0x007AEA00).
//  * The window of the chosen city has the ID 0x0A551C50 and moves with the map (0x007B4C60). Its button to delete is disabled
//    when there is no city (0x007B5101).
// Confidence: probable. Not yet tested in game.

#include "region/RegionInterface.h"
#include "catalogue/CatalogueModel.h"
#include "dialogs/DialogReader.h"

#include "cIGZWin.h"
#include "cIGZWinBtn.h"
#include "cIGZWinMgr.h"
#include "cISC4App.h"
#include "cISC4Nation.h"
#include "cISC4Region.h"
#include "cISC4RegionalCity.h"
#include "cRZAutoRefCount.h"
#include "cRZBaseString.h"
#include "GZServPtrs.h"
#include "SC4List.h"
#include "SC4String.h"

#include <algorithm>

namespace
{
	constexpr uint32_t kGameWindow = 0x6104489A, kRegionWindow = 0xEA659793;
	constexpr uintptr_t kRegionTable = 0x00AB9260;
	constexpr std::size_t kMapOffset = 0xE0, kChosenOffset = 0xE4, kColumnOffset = 0x08, kRowOffset = 0x0C;
	constexpr uint32_t kCityWindow = 0x0A551C50;
	constexpr uint32_t kSwitched = 0x287259F7;   // the message of a button that was switched
	constexpr uint32_t kToolbars[] = {
		0x6A91DC14, 0xEA8CAD19,   // ornaments
		0x6A91DC16, 0x6A91DC15,   // the buttons at the top
		0x09EBE9EE,               // the name and the population
	};
	constexpr uint32_t kMenus[] = { 0x09EBEE45, 0x09EBEE60 };
	constexpr uint32_t kLegends[] = { 0x0BB0F5E7, 0x6BB92BCA };   // large and small
	constexpr uint32_t kOwn[] = { kCityWindow };

	void HideChild(cIGZWin& region, uint32_t id)
	{
		cIGZWin* const window = region.GetChildWindowFromID(id);
		if (window && window->IsVisible()) window->HideWindow();
	}

	cRZAutoRefCount<cIGZWinBtn> ButtonOf(cIGZWin& region, uint32_t id)
	{
		cRZAutoRefCount<cIGZWinBtn> button;
		if (!region.GetChildAsRecursive(id, GZIID_cIGZWinBtn, button.AsPPVoid())) return {};
		return button;
	}

	cISC4Region* ActiveRegion()
	{
		const cISC4AppPtr app;
		cISC4Nation* const nation = app ? app->GetNation() : nullptr;
		return nation ? nation->GetActiveRegion() : nullptr;
	}

	const uint8_t* PointerAt(const void* object, std::size_t offset) { return *reinterpret_cast<const uint8_t* const*>(static_cast<const uint8_t*>(object) + offset); }

	// Null when the player has chosen none.
	const uint8_t* ChosenPlace(const cIGZWin& region)
	{
		if (*reinterpret_cast<const uintptr_t*>(&region) != kRegionTable) return nullptr;
		const uint8_t* const map = PointerAt(&region, kMapOffset);
		return map ? PointerAt(map, kChosenOffset) : nullptr;
	}

	// Null when there has never been a city at the chosen place.
	cISC4RegionalCity* ChosenCity(const cIGZWin& region)
	{
		const uint8_t* const chosen = ChosenPlace(region);
		cISC4Region* const cities = ActiveRegion();
		if (!chosen || !cities) return nullptr;
		const auto at = [chosen](std::size_t offset) { return *reinterpret_cast<const uint32_t*>(chosen + offset); };
		cRZAutoRefCount<cISC4RegionalCity>* const city = cities->GetCity(at(kColumnOffset), at(kRowOffset));
		return city ? static_cast<cISC4RegionalCity*>(*city) : nullptr;
	}

	template<class Get> std::string TextOf(Get get)
	{
		cRZBaseString text;
		get(text);
		return Catalogue::ToUtf8({ text.ToChar(), text.Strlen() });
	}
}

cIGZWin* Region::Interface::Window()
{
	const cISC4AppPtr app;
	cIGZWin* const main = app ? app->GetMainWindow() : nullptr;
	cIGZWin* const game = main ? main->GetChildWindowFromID(kGameWindow) : nullptr;
	cIGZWin* const region = game ? game->GetChildWindowFromID(kRegionWindow) : nullptr;
	return region && region->IsVisible() ? region : nullptr;
}

void Region::Interface::Hide(cIGZWin& region)
{
	for (const uint32_t id : kToolbars) HideChild(region, id);
	for (const uint32_t id : kMenus) HideChild(region, id);
	for (const uint32_t id : kLegends) HideChild(region, id);
}

void Region::Interface::Show(cIGZWin& region)
{
	for (const uint32_t id : kToolbars) if (cIGZWin* const window = region.GetChildWindowFromID(id)) window->ShowWindow();
	// The large legend belongs to the map of the networks. The player can make it small again.
	const auto transport = ButtonOf(region, City::RegionButton::kTransport);
	cIGZWin* const legend = region.GetChildWindowFromID(kLegends[0]);
	if (legend && transport && transport->IsChecked()) legend->ShowWindow();
}

bool Region::Interface::Read(City::RegionData& data)
{
	cISC4Region* const region = ActiveRegion();
	if (!region) return false;
	if (const SC4String* const name = region->GetName()) data.name = Catalogue::ToUtf8({ name->ToChar(), name->Strlen() });
	SC4List<cRZAutoRefCount<cISC4RegionalCity>> cities;
	region->GetAllCities(cities);
	for (const auto& city : cities)
	{
		if (!city || !city->GetEstablished()) continue;
		++data.cities;
		data.population += city->GetPopulation();
		data.commercialJobs += city->GetCommercialJobs();
		data.industrialJobs += city->GetIndustrialJobs();
	}
	return true;
}

City::Bar::Marks Region::Interface::ReadMarks(cIGZWin& region)
{
	City::Bar::Marks marks;
	for (const uint32_t id : { City::RegionButton::kNames, City::RegionButton::kBoundaries, City::RegionButton::kSatellite, City::RegionButton::kTransport })
		if (const auto button = ButtonOf(region, id); button && button->IsChecked()) marks.on.push_back(id);
	cIGZWin* const remove = region.GetChildWindowFromIDRecursive(City::RegionButton::kDelete);
	if (!remove || !remove->IsEnabled()) marks.unusable.push_back(City::RegionButton::kDelete);   // the only region
	return marks;
}

std::optional<Region::CityWindow> Region::Interface::ReadCity(cIGZWin& region, Population::NumberStyle style)
{
	cIGZWin* const window = region.GetChildWindowFromIDRecursive(kCityWindow);
	if (!window || !window->IsVisible()) return {};
	CityWindow result;
	int32_t left = 0, top = 0;
	Dialogs::Corner(*window, left, top);
	result.original = { static_cast<float>(left), static_cast<float>(top), static_cast<float>(window->GetW()), static_cast<float>(window->GetH()) };
	cIGZWin* const remove = window->GetChildWindowFromIDRecursive(CityButton::kDelete);
	result.canDelete = remove && remove->IsEnabled();
	City::RegionalCityData data;
	if (const cISC4RegionalCity* const city = ChosenCity(region); city && city->GetEstablished())
	{
		data.founded = true;
		data.name = TextOf([city](cIGZString& text) { city->GetCityName(text); });
		data.mayor = TextOf([city](cIGZString& text) { city->GetMayorName(text); });
		data.funds = static_cast<int64_t>(city->GetBudget());
		data.residents = city->GetPopulation();
		data.commercialJobs = city->GetCommercialJobs();
		data.industrialJobs = city->GetIndustrialJobs();
		data.mayorRating = city->GetMayorRating();
		data.difficulty = static_cast<int32_t>(city->GetDifficultyLevel());
	}
	result.city = City::BuildCity(data, style);
	return result;
}

void Region::Interface::Press(cIGZWin& region, uint32_t button)
{
	// The handler of the original does not check that a place is chosen.
	const bool needsPlace = button == CityButton::kPlay || button == CityButton::kImport || button == CityButton::kDelete;
	if (needsPlace && !ChosenPlace(region)) return;
	if (cIGZWinMgr* const manager = region.GetWindowManager())
		manager->PostMessageToTarget(&region, cIGZWin::tWinProcMessageTypes::Command, cIGZWinBtn::tBtnWinProcCommands::Activated, button, 0);
}

void Region::Interface::Switch(cIGZWin& region, uint32_t button)
{
	const auto original = ButtonOf(region, button);
	cIGZWinMgr* const manager = region.GetWindowManager();
	if (!original || !manager) return;
	original->SetChecked(!original->IsChecked());
	// The button may have sent the one of the boundaries itself. Twice does no harm: the game only reads the button.
	const uint32_t command = button == City::RegionButton::kBoundaries ? kSwitched : cIGZWinBtn::tBtnWinProcCommands::Activated;
	manager->PostMessageToTarget(&region, cIGZWin::tWinProcMessageTypes::Command, command, button, 0);
}

std::span<const uint32_t> Region::Interface::OwnWindows() { return kOwn; }
